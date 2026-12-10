#include "app.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void stop_watches(ThinApp *app) {
  if (app->proto_watch) {
    g_source_remove(app->proto_watch);
    app->proto_watch = 0;
  }
  if (app->silence_watch) {
    g_source_remove(app->silence_watch);
    app->silence_watch = 0;
  }
  if (app->start_deadline_watch) {
    g_source_remove(app->start_deadline_watch);
    app->start_deadline_watch = 0;
  }
  if (app->proto_chan) {
    g_io_channel_unref(app->proto_chan);
    app->proto_chan = NULL;
  }
}

static void kill_connect_tree(ThinApp *app) {
  if (app->connect_pid > 0) {
    kill(-app->connect_pid, SIGTERM);
    kill(app->connect_pid, SIGTERM);
    g_spawn_close_pid(app->connect_pid);
    app->connect_pid = 0;
  }
  stop_watches(app);
}

static void phase_label(ThinApp *app, const char *phase) {
  const char *msg = "正在连接…";
  if (strcmp(phase, "auth") == 0)
    msg = "验证凭据…";
  else if (strcmp(phase, "machines") == 0)
    msg = "请求虚拟机…";
  else if (strcmp(phase, "start") == 0) {
    msg = "启动虚拟机…";
    gtk_label_set_text(GTK_LABEL(app->conn_hint),
                       "首次启动可能需要几分钟，请勿关机");
  } else if (strcmp(phase, "display") == 0)
    msg = "建立显示连接…";
  gtk_label_set_text(GTK_LABEL(app->conn_label), msg);
  if (strcmp(phase, "start") != 0)
    gtk_label_set_text(GTK_LABEL(app->conn_hint), "");
}

static void handle_result(ThinApp *app, const char *code) {
  stop_watches(app);
  gtk_spinner_stop(GTK_SPINNER(app->conn_spinner));

  if (strcmp(code, "AUTH_FAIL") == 0) {
    if (app->reconnecting) {
      thin_clear_credentials(app);
      thin_set_login_hint(app, "登录凭据已失效，请重新登录", true);
      thin_app_show(app, SCREEN_LOGIN);
      return;
    }
    app->auth_fail_count++;
    bool contact = app->auth_fail_count >= AUTH_FAIL_CONTACT_AFTER;
    thin_set_login_hint(app, "用户名或密码错误", contact);
    gtk_widget_grab_focus(app->login_pass);
    /* keep username; clear session pass */
    thin_secure_free(&app->session_pass);
    thin_app_show(app, SCREEN_LOGIN);
    return;
  }
  if (strcmp(code, "NETWORK") == 0) {
    thin_show_error(app, "网络错误", "无法连接 Ravada。请检查网络与时钟。");
    return;
  }
  if (strcmp(code, "NO_MACHINES") == 0) {
    thin_show_error(app, "无虚拟机", "该用户没有可用的虚拟机。");
    return;
  }
  if (strcmp(code, "VV_FAIL") == 0) {
    thin_show_error(app, "显示连接失败", "无法获取虚拟机显示文件。");
    return;
  }
  if (strcmp(code, "NEED_SELECT") == 0) {
    thin_populate_vm_grid(app, app->stdout_buf ? app->stdout_buf->str : "");
    return;
  }
  if (strcmp(code, "OK") == 0) {
    app->auth_fail_count = 0;
    const char *vv = app->pending_vv;
    if ((!vv || !*vv) && app->stdout_buf) {
      /* last line ending with .vv */
      char *dup = g_strdup(app->stdout_buf->str);
      char *save = NULL;
      for (char *line = strtok_r(dup, "\n", &save); line;
           line = strtok_r(NULL, "\n", &save)) {
        if (strstr(line, ".vv")) {
          free(app->pending_vv);
          app->pending_vv = g_strdup(line);
          vv = app->pending_vv;
        }
      }
      g_free(dup);
    }
    if (!vv || access(vv, R_OK) != 0)
      vv = "/run/thinos/session.vv";
    thin_start_session(app, vv);
    return;
  }
  thin_show_error(app, "连接失败", code);
}

static void on_connect_exit(GPid pid, gint status, gpointer data) {
  ThinApp *app = data;
  (void)pid;
  app->connect_pid = 0;
  stop_watches(app);
  gtk_spinner_stop(GTK_SPINNER(app->conn_spinner));

  int code = -1;
  if (WIFEXITED(status))
    code = WEXITSTATUS(status);

  /* Prefer RESULT already handled via proto; if not, map exit codes */
  if (code == 11) {
    handle_result(app, "AUTH_FAIL");
  } else if (code == 10) {
    handle_result(app, "NETWORK");
  } else if (code == 13) {
    if (app->stdout_buf && strstr(app->stdout_buf->str, "NO_MACHINES"))
      handle_result(app, "NO_MACHINES");
    else
      handle_result(app, "VV_FAIL");
  } else if (code == 30) {
    handle_result(app, "NEED_SELECT");
  } else if (code == 0) {
    handle_result(app, "OK");
  } else if (code > 0) {
    char buf[64];
    snprintf(buf, sizeof(buf), "退出码 %d", code);
    thin_show_error(app, "连接失败", buf);
  }
}

static gboolean on_silence(gpointer data) {
  ThinApp *app = data;
  gint64 now = g_get_monotonic_time() / 1000;
  if (now - app->last_phase_ms > SILENCE_WATCHDOG_SEC * 1000LL) {
    kill_connect_tree(app);
    thin_set_login_hint(app, "连接超时，请重试", false);
    thin_app_show(app, SCREEN_LOGIN);
    app->silence_watch = 0;
    return G_SOURCE_REMOVE;
  }
  return G_SOURCE_CONTINUE;
}

static gboolean on_start_deadline(gpointer data) {
  ThinApp *app = data;
  kill_connect_tree(app);
  thin_set_login_hint(app, "虚拟机仍在启动，请稍后重试", false);
  thin_app_show(app, SCREEN_LOGIN);
  app->start_deadline_watch = 0;
  return G_SOURCE_REMOVE;
}

static void handle_phase(ThinApp *app, const char *phase) {
  app->last_phase_ms = g_get_monotonic_time() / 1000;
  phase_label(app, phase);
  if (strcmp(phase, "start") == 0 && !app->in_start_phase) {
    app->in_start_phase = true;
    if (!app->start_deadline_watch)
      app->start_deadline_watch =
          g_timeout_add_seconds(START_ABSOLUTE_SEC, on_start_deadline, app);
  }
}

static gboolean on_proto_data(GIOChannel *ch, GIOCondition cond, gpointer data) {
  ThinApp *app = data;
  (void)cond;
  gchar buf[256];
  gsize n = 0;
  GError *err = NULL;
  GIOStatus st = g_io_channel_read_chars(ch, buf, sizeof(buf) - 1, &n, &err);
  if (err) {
    g_error_free(err);
    return TRUE;
  }
  if (st == G_IO_STATUS_EOF)
    return FALSE;
  if (n == 0)
    return TRUE;
  buf[n] = 0;
  if (!app->proto_buf)
    app->proto_buf = g_string_new(NULL);
  g_string_append(app->proto_buf, buf);

  char *save = NULL;
  char *text = app->proto_buf->str;
  char *line;
  GString *remain = g_string_new(NULL);
  /* process complete lines */
  char *dup = g_strdup(text);
  g_string_truncate(app->proto_buf, 0);
  for (line = strtok_r(dup, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
    /* if last chunk had no newline, strtok still gives it — check original */
    if (strcmp(line, "PHASE 1 auth") == 0 || strncmp(line, "PHASE 1 auth", 12) == 0)
      handle_phase(app, "auth");
    else if (strncmp(line, "PHASE 1 machines", 16) == 0)
      handle_phase(app, "machines");
    else if (strncmp(line, "PHASE 1 start", 13) == 0)
      handle_phase(app, "start");
    else if (strncmp(line, "PHASE 1 display", 15) == 0)
      handle_phase(app, "display");
    else if (strncmp(line, "RESULT 1 ", 9) == 0)
      handle_result(app, line + 9);
    else
      g_string_append(remain, line); /* incomplete? ignore incomplete mid */
  }
  /* Keep trailing partial line if text didn't end with \n */
  if (text[strlen(text) - 1] != '\n' && remain->len) {
    /* last token may be partial — already consumed; use simpler approach */
  }
  g_free(dup);
  g_string_free(remain, TRUE);

  /* Simpler line parser: rebuild from raw accumulating correctly */
  return TRUE;
}

/* Better proto reader: line-oriented */
static gboolean on_proto_line(GIOChannel *ch, GIOCondition cond, gpointer data) {
  ThinApp *app = data;
  (void)cond;
  gchar *line = NULL;
  gsize len = 0;
  GError *err = NULL;
  GIOStatus st = g_io_channel_read_line(ch, &line, &len, NULL, &err);
  if (err) {
    g_error_free(err);
    return TRUE;
  }
  if (st == G_IO_STATUS_EOF) {
    g_free(line);
    return FALSE;
  }
  if (!line)
    return TRUE;
  g_strchomp(line);
  if (strncmp(line, "PHASE 1 ", 8) == 0)
    handle_phase(app, line + 8);
  else if (strncmp(line, "RESULT 1 ", 9) == 0)
    handle_result(app, line + 9);
  g_free(line);
  return TRUE;
}

static gboolean on_stdout_data(GIOChannel *ch, GIOCondition cond, gpointer data) {
  ThinApp *app = data;
  (void)cond;
  gchar *line = NULL;
  gsize len = 0;
  if (g_io_channel_read_line(ch, &line, &len, NULL, NULL) != G_IO_STATUS_NORMAL) {
    g_free(line);
    return TRUE;
  }
  if (!app->stdout_buf)
    app->stdout_buf = g_string_new(NULL);
  if (line) {
    g_string_append(app->stdout_buf, line);
    g_strchomp(line);
    if (strstr(line, ".vv")) {
      free(app->pending_vv);
      app->pending_vv = g_strdup(line);
    }
    g_free(line);
  }
  return TRUE;
}

void thin_cancel_connect(ThinApp *app) {
  kill_connect_tree(app);
  gtk_spinner_stop(GTK_SPINNER(app->conn_spinner));
  thin_set_login_hint(app, "已取消连接", false);
  thin_app_show(app, SCREEN_LOGIN);
}

void thin_begin_connect(ThinApp *app, const char *user, const char *pass,
                        const char *machine, bool reconnect) {
  kill_connect_tree(app);
  if (app->stdout_buf)
    g_string_truncate(app->stdout_buf, 0);
  else
    app->stdout_buf = g_string_new(NULL);
  if (app->proto_buf)
    g_string_truncate(app->proto_buf, 0);

  free(app->session_user);
  app->session_user = g_strdup(user);
  if (!reconnect || !app->session_pass) {
    thin_secure_free(&app->session_pass);
    app->session_pass = g_strdup(pass ? pass : "");
  }
  app->reconnecting = reconnect;
  app->in_start_phase = false;
  app->last_phase_ms = g_get_monotonic_time() / 1000;
  free(app->selected_machine);
  app->selected_machine = machine ? g_strdup(machine) : NULL;

  gtk_label_set_text(GTK_LABEL(app->conn_label), "验证凭据…");
  gtk_label_set_text(GTK_LABEL(app->conn_hint), "");
  gtk_spinner_start(GTK_SPINNER(app->conn_spinner));
  thin_app_show(app, SCREEN_CONNECTING);

  const char *connect_bin = getenv("THINOS_CONNECT");
  if (!connect_bin || !*connect_bin)
    connect_bin = "/usr/local/thinos/bin/ravada-connect";

  int pipe_out[2], pipe_proto[2], pipe_cred[2];
  if (pipe(pipe_out) < 0 || pipe(pipe_proto) < 0 || pipe(pipe_cred) < 0) {
    thin_show_error(app, "内部错误", "无法创建管道");
    return;
  }

  pid_t pid = fork();
  if (pid < 0) {
    thin_show_error(app, "内部错误", "无法启动连接进程");
    return;
  }
  if (pid == 0) {
    /* child */
    setsid();
    close(pipe_out[0]);
    close(pipe_proto[0]);
    close(pipe_cred[0]);
    dup2(pipe_out[1], STDOUT_FILENO);
    dup2(pipe_proto[1], 3);
    /* credentials on fd 4 */
    if (pipe_cred[1] != 4) {
      dup2(pipe_cred[1], 4);
      close(pipe_cred[1]);
    }
    close(pipe_out[1]);
    close(pipe_proto[1]);

    char profile[64];
    snprintf(profile, sizeof(profile), "%s",
             app->default_profile ? app->default_profile : "office");
    char *active = thin_read_file("/var/lib/thinos/active-profile");
    if (active) {
      g_strchomp(active);
      if (*active)
        snprintf(profile, sizeof(profile), "%s", active);
      free(active);
    }

    char *argv[16];
    int i = 0;
    argv[i++] = (char *)connect_bin;
    argv[i++] = "--user";
    argv[i++] = (char *)user;
    argv[i++] = "--pass-fd";
    argv[i++] = "4";
    argv[i++] = "--profile";
    argv[i++] = profile;
    if (machine) {
      argv[i++] = "--machine";
      argv[i++] = (char *)machine;
    }
    argv[i] = NULL;
    execv(connect_bin, argv);
    _exit(127);
  }

  /* parent: write password to cred pipe then close */
  close(pipe_out[1]);
  close(pipe_proto[1]);
  close(pipe_cred[0]);
  const char *pw = pass ? pass : "";
  if (write(pipe_cred[1], pw, strlen(pw)) < 0) { /* ignore */
  }
  close(pipe_cred[1]);

  app->connect_pid = pid;
  app->connect_stdout = pipe_out[0];
  app->connect_proto = pipe_proto[0];

  GIOChannel *out_ch = g_io_channel_unix_new(pipe_out[0]);
  g_io_channel_set_encoding(out_ch, NULL, NULL);
  g_io_channel_set_flags(out_ch, G_IO_FLAG_NONBLOCK, NULL);
  g_io_add_watch(out_ch, G_IO_IN | G_IO_HUP, on_stdout_data, app);
  g_io_channel_unref(out_ch);

  app->proto_chan = g_io_channel_unix_new(pipe_proto[0]);
  g_io_channel_set_encoding(app->proto_chan, NULL, NULL);
  g_io_channel_set_flags(app->proto_chan, G_IO_FLAG_NONBLOCK, NULL);
  app->proto_watch =
      g_io_add_watch(app->proto_chan, G_IO_IN | G_IO_HUP, on_proto_line, app);

  app->silence_watch = g_timeout_add_seconds(2, on_silence, app);
  g_child_watch_add(pid, on_connect_exit, app);

  (void)on_proto_data; /* unused alternate */
}
