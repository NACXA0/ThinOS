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

static gboolean hide_bar(gpointer data) {
  ThinApp *app = data;
  if (app->session_bar)
    gtk_widget_hide(app->session_bar);
  app->bar_visible = false;
  app->bar_hide_source = 0;
  return G_SOURCE_REMOVE;
}

static void show_bar(ThinApp *app) {
  if (!app->session_bar)
    return;
  gtk_widget_show_all(app->session_bar);
  app->bar_visible = true;
  if (app->bar_hide_source)
    g_source_remove(app->bar_hide_source);
  app->bar_hide_source =
      g_timeout_add(EDGE_HIDE_MS, hide_bar, app);
  thin_update_clocks(app);
}

static gboolean on_root_motion(GtkWidget *w, GdkEventMotion *e, gpointer data) {
  (void)w;
  ThinApp *app = data;
  if (!app->session_active)
    return FALSE;
  GdkScreen *scr = gdk_screen_get_default();
  int h = gdk_screen_get_height(scr);
  if (e->y_root >= h - 8)
    show_bar(app);
  return FALSE;
}

static void on_vol_clicked(GtkButton *b, gpointer data) {
  (void)b;
  (void)data;
  /* cycle mute via wpctl if available */
  g_spawn_command_line_async(
      "sh -c 'wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null | grep -q MUTED "
      "&& wpctl set-mute @DEFAULT_AUDIO_SINK@ 0 || wpctl set-mute "
      "@DEFAULT_AUDIO_SINK@ 1'",
      NULL);
}

static gboolean poll_net(gpointer data) {
  ThinApp *app = data;
  if (!app->session_active || !app->bar_net)
    return G_SOURCE_CONTINUE;
  FILE *p = popen("ip -4 route show default 2>/dev/null | head -1", "r");
  char buf[256] = {0};
  if (p) {
    if (!fgets(buf, sizeof(buf), p))
      buf[0] = 0;
    pclose(p);
  }
  gtk_label_set_text(GTK_LABEL(app->bar_net), buf[0] ? "网络:通" : "网络:断");
  thin_update_clocks(app);
  return G_SOURCE_CONTINUE;
}

void thin_build_session_bar(ThinApp *app) {
  app->session_bar = gtk_window_new(GTK_WINDOW_POPUP);
  gtk_window_set_type_hint(GTK_WINDOW(app->session_bar),
                           GDK_WINDOW_TYPE_HINT_DOCK);
  gtk_window_set_decorated(GTK_WINDOW(app->session_bar), FALSE);
  gtk_window_set_keep_above(GTK_WINDOW(app->session_bar), TRUE);
  gtk_widget_set_size_request(app->session_bar, gdk_screen_get_width(
                                                    gdk_screen_get_default()),
                              48);

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_container_set_border_width(GTK_CONTAINER(box), 8);
  app->bar_vol = gtk_button_new_with_label("音量");
  gtk_widget_set_size_request(app->bar_vol, 88, 44);
  g_signal_connect(app->bar_vol, "clicked", G_CALLBACK(on_vol_clicked), app);
  app->bar_net = gtk_label_new("网络:…");
  app->bar_clock = gtk_label_new("00:00");
  gtk_box_pack_start(GTK_BOX(box), app->bar_vol, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), app->bar_net, FALSE, FALSE, 0);
  gtk_box_pack_end(GTK_BOX(box), app->bar_clock, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(app->session_bar), box);

  GdkScreen *scr = gdk_screen_get_default();
  int w = gdk_screen_get_width(scr);
  int h = gdk_screen_get_height(scr);
  gtk_window_move(GTK_WINDOW(app->session_bar), 0, h - 48);
  gtk_widget_set_size_request(app->session_bar, w, 48);
  gtk_widget_hide(app->session_bar);

  g_timeout_add_seconds(5, poll_net, app);
}

void thin_session_bar_set_active(ThinApp *app, bool on) {
  if (!on) {
    if (app->session_bar)
      gtk_widget_hide(app->session_bar);
    app->bar_visible = false;
    return;
  }
  show_bar(app);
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

  /* edge detection on root window via gtk event on hidden window still? */
  gtk_widget_add_events(app->window, GDK_POINTER_MOTION_MASK);
  g_signal_connect(app->window, "motion-notify-event", G_CALLBACK(on_root_motion),
                   app);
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
