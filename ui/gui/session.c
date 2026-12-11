#include "app.h"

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

static gboolean idle_tick(gpointer data) {
  ThinApp *app = data;
  if (app->idle_minutes <= 0)
    return G_SOURCE_CONTINUE;
  unsigned long idle = thin_xss_idle_ms(app);
  unsigned long limit = (unsigned long)app->idle_minutes * 60UL * 1000UL;
  if (idle < limit)
    return G_SOURCE_CONTINUE;

  /* enter lock */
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

  /* disconnect → reconnect */
  reconnect_attempt++;
  if (reconnect_attempt > app->reconnect_tries) {
    thin_show_error(app, "会话断开", "重连已用尽。");
    thin_clear_credentials(app);
    reconnect_attempt = 0;
    return;
  }
  if (app->session_user && app->session_pass) {
    char *u = g_strdup(app->session_user);
    char *p = g_strdup(app->session_pass);
    thin_begin_connect(app, u, p, app->selected_machine, true);
    thin_secure_free(&p);
    g_free(u);
  } else {
    thin_app_show(app, SCREEN_LOGIN);
  }
}

void thin_start_session(ThinApp *app, const char *vv_path) {
  thin_stop_session(app, false);
  unlink("/run/thinos/exit-session");

  pid_t pid = fork();
  if (pid < 0) {
    thin_show_error(app, "会话失败", "无法启动 remote-viewer");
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
  if (app->viewer_pid > 0) {
    if (user_exit)
      g_spawn_command_line_async("touch /run/thinos/exit-session", NULL);
    kill(app->viewer_pid, SIGTERM);
    g_spawn_close_pid(app->viewer_pid);
    app->viewer_pid = 0;
  }
  if (app->viewer_watch) {
    g_source_remove(app->viewer_watch);
    app->viewer_watch = 0;
  }
  app->session_active = false;
  thin_session_bar_set_active(app, false);
  g_spawn_command_line_async("pkill -x remote-viewer", NULL);
}
