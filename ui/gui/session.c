#include "app.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int reconnect_attempt;

void thin_build_session_bar(ThinApp *app) {
  /* No overlay during a remote session. Volume and network live on the
     login/lock status band. */
  app->session_bar = NULL;
  app->bar_vol = NULL;
  app->bar_net = NULL;
  app->bar_clock = NULL;
  app->bar_visible = false;
  app->bar_hide_source = 0;
}

void thin_session_bar_set_active(ThinApp *app, bool on) {
  (void)app;
  (void)on;
}

static ThinScreen thin_visible_screen(ThinApp *app) {
  if (!app->stack)
    return SCREEN_LOGIN;
  const char *n = gtk_stack_get_visible_child_name(GTK_STACK(app->stack));
  if (!n)
    return SCREEN_LOGIN;
  if (strcmp(n, "splash") == 0)
    return SCREEN_SPLASH;
  if (strcmp(n, "login") == 0)
    return SCREEN_LOGIN;
  if (strcmp(n, "connecting") == 0)
    return SCREEN_CONNECTING;
  if (strcmp(n, "vm_select") == 0)
    return SCREEN_VM_SELECT;
  if (strcmp(n, "error") == 0)
    return SCREEN_ERROR;
  if (strcmp(n, "lock") == 0)
    return SCREEN_LOCK;
  if (strcmp(n, "admin") == 0)
    return SCREEN_ADMIN;
  return SCREEN_LOGIN;
}

static gboolean idle_tick(gpointer data) {
  ThinApp *app = data;
  if (app->idle_minutes <= 0)
    return G_SOURCE_CONTINUE;

  ThinScreen vis = thin_visible_screen(app);
  /* Only lock from login or while a remote session is active (window hidden).
     Never interrupt connect / error / admin / splash. */
  if (vis == SCREEN_CONNECTING || vis == SCREEN_ERROR || vis == SCREEN_ADMIN ||
      vis == SCREEN_SPLASH || vis == SCREEN_VM_SELECT || vis == SCREEN_LOCK)
    return G_SOURCE_CONTINUE;
  if (vis != SCREEN_LOGIN && !app->session_active)
    return G_SOURCE_CONTINUE;

  unsigned long idle = thin_xss_idle_ms(app);
  unsigned long limit = (unsigned long)app->idle_minutes * 60UL * 1000UL;
  if (idle < limit)
    return G_SOURCE_CONTINUE;

  app->lock_is_cover = app->from_auto_login && app->session_active;
  if (app->lock_is_cover) {
    gtk_label_set_text(GTK_LABEL(app->lock_hint), "按任意键继续");
    gtk_widget_hide(gtk_widget_get_parent(app->lock_pass));
    gtk_widget_hide(app->lock_unlock);
  } else {
    gtk_label_set_text(GTK_LABEL(app->lock_hint),
                       app->session_active ? "解锁" : "解锁后返回登录");
    gtk_widget_show(gtk_widget_get_parent(app->lock_pass));
    gtk_widget_show(app->lock_unlock);
  }
  thin_session_bar_set_active(app, false);
  gtk_widget_show(app->window);
  gtk_window_present(GTK_WINDOW(app->window));
  thin_app_show(app, SCREEN_LOCK);
  return G_SOURCE_CONTINUE;
}

void thin_arm_idle(ThinApp *app) {
  if (app->idle_minutes <= 0)
    return;
  if (!app->idle_timer)
    app->idle_timer = g_timeout_add_seconds(15, idle_tick, app);
}

void thin_disarm_idle(ThinApp *app) {
  if (app->idle_timer) {
    g_source_remove(app->idle_timer);
    app->idle_timer = 0;
  }
}

static gboolean delayed_reconnect(gpointer data) {
  ThinApp *app = data;
  app->reconnect_timer = 0;
  if (!app->session_user || !app->session_pass) {
    thin_app_show(app, SCREEN_LOGIN);
    return G_SOURCE_REMOVE;
  }
  char *u = g_strdup(app->session_user);
  char *p = g_strdup(app->session_pass);
  thin_begin_connect(app, u, p, app->selected_machine, true);
  thin_secure_free(&p);
  g_free(u);
  return G_SOURCE_REMOVE;
}

static void on_viewer_exit(GPid pid, gint status, gpointer data) {
  ThinApp *app = data;
  (void)pid;
  (void)status;
  app->viewer_pid = 0;
  app->viewer_watch = 0;
  app->session_active = false;
  thin_session_bar_set_active(app, false);
  gtk_widget_show(app->window);

  if (access("/run/thinos/exit-session", F_OK) == 0) {
    unlink("/run/thinos/exit-session");
    thin_clear_credentials(app);
    thin_app_show(app, SCREEN_LOGIN);
    reconnect_attempt = 0;
    return;
  }

  reconnect_attempt++;
  if (reconnect_attempt > app->reconnect_tries) {
    thin_show_error(app, "会话已断开", "自动重连已用尽，可手动重试。");
    thin_clear_credentials(app);
    reconnect_attempt = 0;
    return;
  }
  if (app->session_user && app->session_pass) {
    int delay = app->reconnect_delay_sec > 0 ? app->reconnect_delay_sec : 2;
    if (app->reconnect_timer)
      g_source_remove(app->reconnect_timer);
    app->reconnect_timer =
        g_timeout_add_seconds((guint)delay, delayed_reconnect, app);
  } else {
    thin_app_show(app, SCREEN_LOGIN);
  }
}

void thin_start_session(ThinApp *app, const char *vv_path) {
  thin_stop_session(app, false);
  unlink("/run/thinos/exit-session");

  pid_t pid = fork();
  if (pid < 0) {
    thin_show_error(app, "无法打开桌面", "本地查看器未能启动。");
    return;
  }
  if (pid == 0) {
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    setsid();
    execlp("remote-viewer", "remote-viewer", "--full-screen",
           "--kiosk-quit=on-disconnect", vv_path, (char *)NULL);
    _exit(127);
  }

  app->viewer_pid = pid;
  app->session_active = true;
  reconnect_attempt = 0;
  app->viewer_watch = g_child_watch_add(pid, on_viewer_exit, app);

  gtk_widget_hide(app->window);
  thin_session_bar_set_active(app, true);
  thin_arm_idle(app);
}

void thin_stop_session(ThinApp *app, bool user_exit) {
  if (app->reconnect_timer) {
    g_source_remove(app->reconnect_timer);
    app->reconnect_timer = 0;
  }
  if (app->viewer_watch) {
    g_source_remove(app->viewer_watch);
    app->viewer_watch = 0;
  }
  if (app->viewer_pid > 0) {
    if (user_exit) {
      int fd = open("/run/thinos/exit-session", O_CREAT | O_WRONLY | O_TRUNC,
                    0644);
      if (fd >= 0)
        close(fd);
    }
    kill(app->viewer_pid, SIGTERM);
    for (int i = 0; i < 40; i++) {
      int st = 0;
      pid_t r = waitpid(app->viewer_pid, &st, WNOHANG);
      if (r == app->viewer_pid || (r < 0 && errno == ECHILD))
        break;
      if (i == 20)
        kill(app->viewer_pid, SIGKILL);
      g_usleep(50 * 1000);
    }
    g_spawn_close_pid(app->viewer_pid);
    app->viewer_pid = 0;
  }
  app->session_active = false;
  thin_session_bar_set_active(app, false);
  /* Intentionally no blanket pkill — that raced with a freshly forked viewer. */
}
