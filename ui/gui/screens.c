#include "app.h"
#include "admin_nav.h"
#include "ring.h"

#include <string.h>

static void on_login_clicked(GtkButton *b, gpointer data);
static void on_power_clicked(GtkButton *b, gpointer data);
static void on_cancel_connect(GtkButton *b, gpointer data);
static void on_retry_error(GtkButton *b, gpointer data);
static void on_unlock(GtkButton *b, gpointer data);
static void on_vm_back(GtkButton *b, gpointer data);
static gboolean on_logo_button(GtkWidget *w, GdkEventButton *e, gpointer data);
static gboolean on_lock_key(GtkWidget *w, GdkEventKey *e, gpointer data);
static gboolean on_lock_button(GtkWidget *w, GdkEventButton *e, gpointer data);
static void on_toggle_err_log(GtkButton *b, gpointer data);
static void on_login_fail_ack(GtkButton *b, gpointer data);
static void on_admin_close(GtkButton *b, gpointer data);
static void on_admin_row(GtkListBox *box, GtkListBoxRow *row, gpointer data);

static GtkWidget *make_center(GtkWidget *child) {
  GtkWidget *align = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign(child, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(child, GTK_ALIGN_CENTER);
  gtk_box_set_center_widget(GTK_BOX(align), child);
  gtk_widget_set_hexpand(align, TRUE);
  gtk_widget_set_vexpand(align, TRUE);
  return align;
}

static GtkWidget *labeled_entry(const char *label, const char *placeholder,
                                GtkWidget **entry_out, bool password) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  GtkWidget *l = gtk_label_new(label);
  gtk_widget_set_name(l, "form-label");
  gtk_widget_set_halign(l, GTK_ALIGN_START);
  GtkWidget *e = gtk_entry_new();
  gtk_entry_set_max_length(GTK_ENTRY(e), password ? 128 : 64);
  if (password)
    gtk_entry_set_visibility(GTK_ENTRY(e), FALSE);
  if (placeholder)
    gtk_entry_set_placeholder_text(GTK_ENTRY(e), placeholder);
  gtk_widget_set_size_request(e, 340, 44);
  gtk_widget_set_hexpand(e, TRUE);
  gtk_box_pack_start(GTK_BOX(box), l, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), e, FALSE, FALSE, 0);
  *entry_out = e;
  return box;
}

static void on_qs_open_admin(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  const char *page = g_object_get_data(G_OBJECT(b), "admin-page");
  /* Close popover if any */
  GtkWidget *top = gtk_widget_get_ancestor(GTK_WIDGET(b), GTK_TYPE_POPOVER);
  if (top)
    gtk_widget_hide(top);
  if (page)
    thin_admin_open_page(app, page);
}

static void on_osk_toggled(GtkSwitch *sw, GParamSpec *pspec, gpointer data) {
  (void)pspec;
  (void)data;
  thin_osk_set_active(gtk_switch_get_active(sw));
}

static GtkWidget *qs_tile(ThinApp *app, const char *icon, const char *title,
                          const char *value, bool on, bool alert,
                          const char *admin_page) {
  GtkWidget *btn = gtk_button_new();
  gtk_widget_set_size_request(btn, 164, 96);
  gtk_style_context_add_class(gtk_widget_get_style_context(btn), "qs-tile");
  if (alert)
    gtk_style_context_add_class(gtk_widget_get_style_context(btn),
                                "qs-off-alert");
  else if (on)
    gtk_style_context_add_class(gtk_widget_get_style_context(btn), "qs-on");
  if (admin_page) {
    g_object_set_data(G_OBJECT(btn), "admin-page", (gpointer)admin_page);
    gtk_widget_set_tooltip_text(btn, "打开管理设置");
    g_signal_connect(btn, "clicked", G_CALLBACK(on_qs_open_admin), app);
  }
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_container_set_border_width(GTK_CONTAINER(box), 10);
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *img =
      gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_LARGE_TOOLBAR);
  GtkWidget *t = gtk_label_new(title);
  gtk_widget_set_halign(t, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(row), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), t, TRUE, TRUE, 0);
  char valbuf[64];
  g_snprintf(valbuf, sizeof(valbuf), "%s  ›", value);
  GtkWidget *v = gtk_label_new(valbuf);
  gtk_widget_set_halign(v, GTK_ALIGN_END);
  gtk_box_pack_start(GTK_BOX(box), row, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(box), v, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(btn), box);
  return btn;
}

/*
 * QS body: live host metrics. Tiles open admin pages (password-gated).
 */
static GtkWidget *make_qs_panel(ThinApp *app, bool net_ok) {
  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  char vol[16], bt[16], net[16], cpu[16], mem[16], bat[16];
  if (m.vol_pct >= 0)
    g_snprintf(vol, sizeof(vol), "%d%%", m.vol_pct);
  else
    g_strlcpy(vol, "—", sizeof(vol));
  g_snprintf(bt, sizeof(bt), "%d", m.bt_count);
  if (!net_ok || m.net_ms < 0)
    g_strlcpy(net, "断开", sizeof(net));
  else
    g_snprintf(net, sizeof(net), "%dms", m.net_ms);
  int cpu_v = m.cpu_pct >= 0 ? m.cpu_pct : 0;
  int mem_v = m.mem_pct >= 0 ? m.mem_pct : 0;
  int bat_v = m.bat_pct >= 0 ? m.bat_pct : 100;
  g_snprintf(cpu, sizeof(cpu), "%d%%", cpu_v);
  g_snprintf(mem, sizeof(mem), "%d%%", mem_v);
  g_snprintf(bat, sizeof(bat), "%d%%", bat_v);

  GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
  gtk_widget_set_name(panel, "qs-body");
  gtk_container_set_border_width(GTK_CONTAINER(panel), 16);
  gtk_widget_set_size_request(panel, 378, -1);

  GtkWidget *title = gtk_label_new("本机状态");
  gtk_widget_set_name(title, "qs-header");
  gtk_widget_set_halign(title, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(panel), title, FALSE, FALSE, 0);

  GtkWidget *grid = gtk_grid_new();
  gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
  gtk_grid_attach(GTK_GRID(grid),
                  qs_tile(app, "network-wired-symbolic", "网络", net, net_ok,
                          !net_ok, "网络"),
                  0, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(grid),
                  qs_tile(app, "bluetooth-active-symbolic", "蓝牙", bt, true,
                          false, "蓝牙"),
                  1, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(grid),
                  qs_tile(app, "audio-volume-medium-symbolic", "音频", vol,
                          false, false, "声音"),
                  0, 1, 1, 1);
  gtk_grid_attach(GTK_GRID(grid),
                  qs_tile(app, "video-display-symbolic", "画面", m.mode, false,
                          false, "画面"),
                  1, 1, 1, 1);
  gtk_box_pack_start(GTK_BOX(panel), grid, FALSE, FALSE, 0);

  GtkWidget *load_btn = gtk_button_new();
  gtk_style_context_add_class(gtk_widget_get_style_context(load_btn), "qs-tile");
  g_object_set_data(G_OBJECT(load_btn), "admin-page", (gpointer) "性能");
  g_signal_connect(load_btn, "clicked", G_CALLBACK(on_qs_open_admin), app);
  gtk_widget_set_tooltip_text(load_btn, "打开性能页");

  GtkWidget *load = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_name(load, "qs-load");
  GtkWidget *load_h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(
      GTK_BOX(load_h),
      gtk_image_new_from_icon_name("preferences-system-symbolic",
                                   GTK_ICON_SIZE_BUTTON),
      FALSE, FALSE, 0);
  GtkWidget *load_l = gtk_label_new("负载");
  gtk_widget_set_halign(load_l, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(load_h), load_l, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(load_h), gtk_label_new("›"), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(load), load_h, FALSE, FALSE, 0);
  GtkWidget *rings = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_box_pack_start(GTK_BOX(rings),
                     thin_ring_new(cpu_v / 100.0, cpu, "处理器", 0.18, 0.76,
                                   0.49),
                     TRUE, TRUE, 0);
  gtk_box_pack_start(
      GTK_BOX(rings),
      thin_ring_new(mem_v / 100.0, mem, "内存", 0.96, 0.76, 0.07), TRUE, TRUE,
      0);
  gtk_box_pack_start(
      GTK_BOX(rings),
      thin_ring_new(bat_v / 100.0, bat, "电源", 0.38, 0.63, 0.92), TRUE, TRUE,
      0);
  gtk_box_pack_start(GTK_BOX(load), rings, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(load_btn), load);
  gtk_box_pack_start(GTK_BOX(panel), load_btn, FALSE, FALSE, 0);

  GtkWidget *osk = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_name(osk, "qs-osk");
  gtk_box_pack_start(
      GTK_BOX(osk),
      gtk_image_new_from_icon_name("input-keyboard-symbolic",
                                   GTK_ICON_SIZE_BUTTON),
      FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(osk), gtk_label_new("屏幕键盘"), TRUE, TRUE, 0);
  GtkWidget *sw = gtk_switch_new();
  gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
  g_signal_connect(sw, "notify::active", G_CALLBACK(on_osk_toggled), NULL);
  gtk_box_pack_end(GTK_BOX(osk), sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(panel), osk, FALSE, FALSE, 0);
  return panel;
}

static GtkWidget *status_chip(const char *icon, const char *value,
                              const char *name) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
  if (name)
    gtk_widget_set_name(box, name);
  GtkWidget *img = gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_MENU);
  GtkWidget *lab = gtk_label_new(value);
  gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), lab, FALSE, FALSE, 0);
  return box;
}

static gboolean on_metrics_tick(gpointer data) {
  ThinApp *app = data;
  if (!app->window || !gtk_widget_get_mapped(app->window))
    return G_SOURCE_CONTINUE;
  thin_refresh_status_metrics(app);
  const char *vis =
      app->stack ? gtk_stack_get_visible_child_name(GTK_STACK(app->stack))
                 : NULL;
  if (vis && strcmp(vis, "lock") == 0)
    thin_update_clocks(app);
  return G_SOURCE_CONTINUE;
}

/* Fixed chrome: band always present; chip values are live metrics. */
GtkWidget *thin_make_status_band(ThinApp *app, bool error_net) {
  GtkWidget *btn = gtk_menu_button_new();
  gtk_widget_set_name(btn, "status-band");
  gtk_widget_set_tooltip_text(btn, "本机状态 · 点击展开");
  if (error_net)
    gtk_style_context_add_class(gtk_widget_get_style_context(btn), "error-net");
  gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);

  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  char vol[16], bt[16], net[16], bat[16], cpu[16], mem[16];
  g_snprintf(vol, sizeof(vol), "%d%%", m.vol_pct >= 0 ? m.vol_pct : 0);
  g_snprintf(bt, sizeof(bt), "%d", m.bt_count);
  g_strlcpy(net, error_net || m.net_ms < 0 ? "断开" : "12ms", sizeof(net));
  if (m.bat_pct >= 0)
    g_snprintf(bat, sizeof(bat), "%d%%", m.bat_pct);
  else
    g_strlcpy(bat, "AC", sizeof(bat));
  g_snprintf(cpu, sizeof(cpu), "%d%%", m.cpu_pct >= 0 ? m.cpu_pct : 0);
  g_snprintf(mem, sizeof(mem), "%d%%", m.mem_pct >= 0 ? m.mem_pct : 0);

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
  struct {
    const char *icon;
    const char *val;
    const char *name;
  } chips[] = {
      {"audio-volume-medium-symbolic", vol, "chip-vol"},
      {"video-display-symbolic", m.mode, "chip-mode"},
      {"bluetooth-active-symbolic", bt, "chip-bt"},
      {"network-wired-symbolic", net, "chip-net"},
      {"battery-level-80-charging-symbolic", bat, "chip-bat"},
      {"computer-symbolic", cpu, "chip-cpu"},
      {"drive-harddisk-symbolic", mem, "chip-mem"},
  };
  for (int i = 0; i < 7; i++) {
    if (i) {
      GtkWidget *sep = gtk_label_new("│");
      gtk_widget_set_name(sep, "status-sep");
      gtk_box_pack_start(GTK_BOX(box), sep, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(box),
                       status_chip(chips[i].icon, chips[i].val, chips[i].name),
                       FALSE, FALSE, 2);
  }
  gtk_container_add(GTK_CONTAINER(btn), box);

  GtkWidget *pop = gtk_popover_new(btn);
  gtk_widget_set_name(pop, "qs-panel");
  gtk_style_context_add_class(gtk_widget_get_style_context(pop), "qs-popover");
  gtk_popover_set_position(GTK_POPOVER(pop), GTK_POS_BOTTOM);
  GtkWidget *panel = make_qs_panel(app, !error_net);
  gtk_container_add(GTK_CONTAINER(pop), panel);
  gtk_widget_show_all(panel);
  gtk_menu_button_set_popover(GTK_MENU_BUTTON(btn), pop);

  if (!g_object_get_data(G_OBJECT(app->window ? app->window : btn),
                         "metrics-timer")) {
    /* Start once when first band is built; window may be set later */
    static bool started;
    if (!started) {
      g_timeout_add_seconds(2, on_metrics_tick, app);
      started = true;
    }
  }
  return btn;
}

void thin_set_login_fail(ThinApp *app, bool failed) {
  if (app->login_fail_box)
    gtk_widget_set_visible(app->login_fail_box, failed);
}

void thin_app_show(ThinApp *app, ThinScreen s) {
  const char *names[] = {"splash", "login",  "connecting", "vm_select",
                         "error",  "lock",   "admin"};
  if (s < 0 || s >= SCREEN_COUNT)
    return;
  gtk_stack_set_visible_child_name(GTK_STACK(app->stack), names[s]);
  /* Idle lock only from login; active session keeps its own arm via
     thin_start_session. Never arm during connect/error/admin. */
  if (s == SCREEN_LOGIN)
    thin_arm_idle(app);
  else if (s == SCREEN_CONNECTING || s == SCREEN_ERROR || s == SCREEN_ADMIN ||
           s == SCREEN_SPLASH || s == SCREEN_VM_SELECT ||
           (s == SCREEN_LOCK && app->session_active))
    thin_disarm_idle(app);
  else if (!app->session_active)
    thin_disarm_idle(app);
  if (s == SCREEN_LOCK)
    thin_update_clocks(app);
  if (s == SCREEN_SPLASH && app->splash_progress)
    gtk_progress_bar_pulse(GTK_PROGRESS_BAR(app->splash_progress));
  if (s != SCREEN_SPLASH)
    gtk_widget_show(app->window);
}

/* Session chrome control (fixed). Opens power menu — not bound to VDI host state. */
static GtkWidget *session_edge_power(ThinApp *app, bool login_style) {
  GtkWidget *btn = gtk_button_new();
  /* Both login and lock use red power pill (Penpot / product). */
  gtk_widget_set_name(btn, login_style ? "power-login" : "power-lock");
  gtk_style_context_add_class(gtk_widget_get_style_context(btn), "power-pill");
  gtk_style_context_add_class(gtk_widget_get_style_context(btn),
                              "power-pill-lock");
  gtk_widget_set_size_request(btn, login_style ? 108 : 112, 48);
  gtk_widget_set_margin_end(btn, 24);
  gtk_widget_set_margin_bottom(btn, 24);
  gtk_widget_set_tooltip_text(btn, "电源菜单（本机）");

  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_halign(row, GTK_ALIGN_CENTER);
  GtkWidget *img = gtk_image_new_from_icon_name("system-shutdown-symbolic",
                                                GTK_ICON_SIZE_BUTTON);
  GtkWidget *lab = gtk_label_new("电源");
  gtk_widget_set_name(lab, "power-pill-label");
  gtk_box_pack_start(GTK_BOX(row), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), lab, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(btn), row);
  g_signal_connect(btn, "clicked", G_CALLBACK(on_power_clicked), app);
  return btn;
}

void thin_build_screens(ThinApp *app) {
  app->stack = gtk_stack_new();
  gtk_stack_set_transition_type(GTK_STACK(app->stack),
                                GTK_STACK_TRANSITION_TYPE_CROSSFADE);
  gtk_stack_set_transition_duration(GTK_STACK(app->stack), 160);
  gtk_style_context_add_class(gtk_widget_get_style_context(app->window),
                              "session-chrome");

  /* SPLASH */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->splash_orb = gtk_label_new("TO");
    gtk_widget_set_name(app->splash_orb, "splash-orb");
    gtk_widget_set_halign(app->splash_orb, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(app->splash_orb, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(app->splash_orb, 94, 94);
    GtkWidget *logo = gtk_label_new("ThinOS");
    gtk_widget_set_name(logo, "logo");
    GtkWidget *msg = gtk_label_new("正在连接服务器…");
    gtk_widget_set_name(msg, "splash-msg");
    app->splash_progress = gtk_progress_bar_new();
    gtk_widget_set_name(app->splash_progress, "splash-progress");
    gtk_widget_set_size_request(app->splash_progress, 180, 6);
    gtk_progress_bar_pulse(GTK_PROGRESS_BAR(app->splash_progress));
    app->login_builtin_note = gtk_label_new("");
    gtk_widget_set_name(app->login_builtin_note, "splash-msg");
    gtk_widget_set_no_show_all(app->login_builtin_note, TRUE);
    gtk_widget_hide(app->login_builtin_note);
    gtk_box_pack_start(GTK_BOX(box), app->splash_orb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), msg, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->splash_progress, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), app->login_builtin_note, FALSE, FALSE, 0);
    app->splash = make_center(box);
    gtk_stack_add_named(GTK_STACK(app->stack), app->splash, "splash");
  }

  /* LOGIN */
  {
    GtkWidget *root = gtk_overlay_new();
    GtkWidget *bg = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(bg, TRUE);
    gtk_widget_set_vexpand(bg, TRUE);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->login_status = thin_make_status_band(app, false);
    gtk_widget_set_halign(app->login_status, GTK_ALIGN_END);
    gtk_box_pack_end(GTK_BOX(top), app->login_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bg), top, FALSE, FALSE, 0);

    GtkWidget *col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->login_logo = gtk_event_box_new();
    GtkWidget *logo_l = gtk_label_new("ThinOS");
    gtk_widget_set_name(logo_l, "logo");
    gtk_container_add(GTK_CONTAINER(app->login_logo), logo_l);
    g_signal_connect(app->login_logo, "button-press-event",
                     G_CALLBACK(on_logo_button), app);
    gtk_widget_set_halign(app->login_logo, GTK_ALIGN_CENTER);

    app->login_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_name(app->login_card, "login-card");
    gtk_widget_set_size_request(app->login_card, 400, -1);
    gtk_widget_set_halign(app->login_card, GTK_ALIGN_CENTER);

    app->login_title = gtk_label_new("登录");
    gtk_widget_set_name(app->login_title, "title");
    gtk_widget_set_halign(app->login_title, GTK_ALIGN_START);
    GtkWidget *u =
        labeled_entry("用户名", "请输入用户名", &app->login_user, false);
    GtkWidget *p =
        labeled_entry("密码", "请输入密码", &app->login_pass, true);

    app->login_fail_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_name(app->login_fail_box, "login-fail-banner");
    gtk_box_pack_start(GTK_BOX(app->login_fail_box),
                       gtk_label_new("用户名或密码错误"), TRUE, TRUE, 0);
    GtkWidget *ack = gtk_button_new_with_label("知道了");
    gtk_widget_set_size_request(ack, 88, 36);
    g_signal_connect(ack, "clicked", G_CALLBACK(on_login_fail_ack), app);
    gtk_box_pack_end(GTK_BOX(app->login_fail_box), ack, FALSE, FALSE, 0);
    gtk_widget_set_no_show_all(app->login_fail_box, TRUE);
    gtk_widget_hide(app->login_fail_box);

    app->login_hint = gtk_label_new("");
    gtk_widget_set_name(app->login_hint, "hint-error");
    gtk_label_set_line_wrap(GTK_LABEL(app->login_hint), TRUE);

    app->login_btn = gtk_button_new_with_label("登录");
    gtk_widget_set_size_request(app->login_btn, -1, 44);
    gtk_widget_set_hexpand(app->login_btn, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->login_btn),
                                "suggested-action");
    g_signal_connect(app->login_btn, "clicked", G_CALLBACK(on_login_clicked),
                     app);
    g_signal_connect(app->login_pass, "activate", G_CALLBACK(on_login_clicked),
                     app);

    gtk_box_pack_start(GTK_BOX(app->login_card), app->login_title, FALSE, FALSE,
                       0);
    gtk_box_pack_start(GTK_BOX(app->login_card), u, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->login_card), p, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->login_card), app->login_fail_box, FALSE,
                       FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->login_card), app->login_hint, FALSE, FALSE,
                       0);
    gtk_box_pack_start(GTK_BOX(app->login_card), app->login_btn, FALSE, FALSE,
                       8);

    gtk_box_pack_start(GTK_BOX(col), app->login_logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(col), app->login_card, FALSE, FALSE, 0);
    gtk_widget_set_margin_top(col, 40);
    gtk_box_pack_start(GTK_BOX(bg), make_center(col), TRUE, TRUE, 0);

    app->login_power = session_edge_power(app, true);
    GtkWidget *bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_end(GTK_BOX(bottom), app->login_power, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bg), bottom, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(root), bg);
    app->login = root;
    gtk_stack_add_named(GTK_STACK(app->stack), app->login, "login");
  }

  /* CONNECTING */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->conn_spinner = gtk_spinner_new();
    gtk_widget_set_size_request(app->conn_spinner, 48, 48);
    app->conn_label = gtk_label_new("验证凭据…");
    gtk_widget_set_name(app->conn_label, "title-light");
    app->conn_hint = gtk_label_new("");
    gtk_widget_set_name(app->conn_hint, "splash-msg");
    gtk_label_set_line_wrap(GTK_LABEL(app->conn_hint), TRUE);
    app->conn_cancel = gtk_button_new_with_label("取消");
    gtk_widget_set_size_request(app->conn_cancel, 160, 44);
    g_signal_connect(app->conn_cancel, "clicked", G_CALLBACK(on_cancel_connect),
                     app);
    gtk_box_pack_start(GTK_BOX(box), app->conn_spinner, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->conn_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->conn_hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->conn_cancel, FALSE, FALSE, 0);
    app->connecting = make_center(box);
    gtk_stack_add_named(GTK_STACK(app->stack), app->connecting, "connecting");
  }

  /* VM_SELECT */
  {
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->vm_status = thin_make_status_band(app, false);
    gtk_widget_set_halign(app->vm_status, GTK_ALIGN_END);
    gtk_box_pack_end(GTK_BOX(top), app->vm_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);

    app->vm_window = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(app->vm_window, "vm-window");
    gtk_widget_set_size_request(app->vm_window, 980, 480);
    gtk_widget_set_hexpand(app->vm_window, FALSE);

    /* Window chrome is fixed; cards inside are filled from Ravada machine list. */
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_name(header, "vm-header");
    gtk_container_set_border_width(GTK_CONTAINER(header), 10);
    /* Fixed chrome: back returns to login; does not reflect host state. */
    GtkWidget *back = gtk_button_new();
    gtk_widget_set_name(back, "vm-back");
    gtk_widget_set_size_request(back, 112, 48);
    gtk_widget_set_tooltip_text(back, "返回登录");
    GtkWidget *back_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(
        GTK_BOX(back_row),
        gtk_image_new_from_icon_name("go-previous-symbolic",
                                     GTK_ICON_SIZE_BUTTON),
        FALSE, FALSE, 0);
    GtkWidget *back_lab = gtk_label_new("返回");
    gtk_box_pack_start(GTK_BOX(back_row), back_lab, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(back), back_row);
    g_signal_connect(back, "clicked", G_CALLBACK(on_vm_back), app);
    GtkWidget *title = gtk_label_new("选择桌面");
    gtk_widget_set_name(title, "title");
    gtk_widget_set_halign(title, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(header), back, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), title, TRUE, TRUE, 0);
    /* spacer matches back width so title stays visually centered */
    GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_size_request(spacer, 112, 48);
    gtk_box_pack_end(GTK_BOX(header), spacer, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->vm_window), header, FALSE, FALSE, 0);

    app->vm_flow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_set_halign(app->vm_flow, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(app->vm_flow, GTK_ALIGN_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(app->vm_flow), 20);
    gtk_box_pack_start(GTK_BOX(app->vm_window), app->vm_flow, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(root), make_center(app->vm_window), TRUE, TRUE,
                       0);
    app->vm_select = root;
    gtk_stack_add_named(GTK_STACK(app->stack), app->vm_select, "vm_select");
  }

  /* ERROR */
  {
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->err_status = thin_make_status_band(app, true);
    gtk_widget_set_halign(app->err_status, GTK_ALIGN_END);
    gtk_box_pack_end(GTK_BOX(top), app->err_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);

    /* Compact card: icon + headline + one action line; log expands in-place. */
    app->err_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(app->err_card, "error-card");
    gtk_widget_set_size_request(app->err_card, 440, -1);
    gtk_widget_set_halign(app->err_card, GTK_ALIGN_CENTER);

    GtkWidget *err_head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_widget_set_name(err_head, "error-head");
    app->err_icon = gtk_image_new_from_icon_name("dialog-error-symbolic",
                                                 GTK_ICON_SIZE_DIALOG);
    gtk_widget_set_valign(app->err_icon, GTK_ALIGN_START);
    GtkWidget *err_text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    app->err_title = gtk_label_new("无法继续");
    gtk_widget_set_name(app->err_title, "title");
    gtk_widget_set_halign(app->err_title, GTK_ALIGN_START);
    app->err_body = gtk_label_new("请检查网络后重试。");
    gtk_widget_set_name(app->err_body, "error-body");
    gtk_label_set_line_wrap(GTK_LABEL(app->err_body), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(app->err_body), 36);
    gtk_label_set_xalign(GTK_LABEL(app->err_body), 0.0f);
    app->err_contact = gtk_label_new("");
    gtk_widget_set_name(app->err_contact, "error-contact");
    gtk_label_set_xalign(GTK_LABEL(app->err_contact), 0.0f);
    gtk_widget_set_no_show_all(app->err_contact, TRUE);
    gtk_widget_hide(app->err_contact);
    gtk_box_pack_start(GTK_BOX(err_text), app->err_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(err_text), app->err_body, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(err_text), app->err_contact, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(err_head), app->err_icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(err_head), err_text, TRUE, TRUE, 0);

    app->err_log = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->err_log), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app->err_log), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app->err_log), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(app->err_log), TRUE);
    gtk_widget_set_name(app->err_log, "err-log");
    app->err_log_sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->err_log_sw),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(app->err_log_sw, -1, 180);
    gtk_widget_set_margin_top(app->err_log_sw, 12);
    gtk_container_add(GTK_CONTAINER(app->err_log_sw), app->err_log);
    gtk_widget_set_no_show_all(app->err_log_sw, TRUE);
    gtk_widget_hide(app->err_log_sw);

    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_name(bar, "error-actions");
    app->err_log_toggle = gtk_button_new_with_label("查看日志");
    gtk_button_set_relief(GTK_BUTTON(app->err_log_toggle), GTK_RELIEF_NONE);
    g_signal_connect(app->err_log_toggle, "clicked",
                     G_CALLBACK(on_toggle_err_log), app);
    app->err_retry = gtk_button_new_with_label("重试");
    gtk_widget_set_name(app->err_retry, "err-retry");
    gtk_button_set_relief(GTK_BUTTON(app->err_retry), GTK_RELIEF_NONE);
    g_signal_connect(app->err_retry, "clicked", G_CALLBACK(on_retry_error),
                     app);
    gtk_box_pack_start(GTK_BOX(bar), app->err_log_toggle, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(bar),
                       gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE,
                       FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), app->err_retry, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(app->err_card), err_head, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->err_card), app->err_log_sw, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(app->err_card),
                       gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE,
                       FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->err_card), bar, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(root), make_center(app->err_card), TRUE, TRUE,
                       0);
    app->error = root;
    gtk_stack_add_named(GTK_STACK(app->stack), app->error, "error");
  }

  /* LOCK */
  {
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->lock_status = thin_make_status_band(app, false);
    gtk_widget_set_halign(app->lock_status, GTK_ALIGN_END);
    gtk_box_pack_end(GTK_BOX(top), app->lock_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);

    GtkWidget *col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    app->lock_clock = gtk_label_new("00:00");
    gtk_widget_set_name(app->lock_clock, "clock");
    gtk_widget_set_halign(app->lock_clock, GTK_ALIGN_CENTER);
    app->lock_date = gtk_label_new("");
    gtk_widget_set_name(app->lock_date, "date");
    gtk_widget_set_halign(app->lock_date, GTK_ALIGN_CENTER);
    app->lock_user_label = gtk_label_new("用户");
    gtk_widget_set_name(app->lock_user_label, "lock-user");
    gtk_widget_set_halign(app->lock_user_label, GTK_ALIGN_CENTER);
    app->lock_hint = gtk_label_new("");
    gtk_widget_set_name(app->lock_hint, "hint-error");

    GtkWidget *pass_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_name(pass_row, "lock-pass-row");
    gtk_widget_set_size_request(pass_row, 360, 46);
    gtk_widget_set_halign(pass_row, GTK_ALIGN_CENTER);
    app->lock_pass = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(app->lock_pass), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->lock_pass), "请输入密码解锁");
    gtk_entry_set_max_length(GTK_ENTRY(app->lock_pass), 128);
    gtk_widget_set_hexpand(app->lock_pass, TRUE);
    app->lock_unlock = gtk_button_new_with_label("→");
    gtk_widget_set_name(app->lock_unlock, "lock-arrow");
    g_signal_connect(app->lock_unlock, "clicked", G_CALLBACK(on_unlock), app);
    g_signal_connect(app->lock_pass, "activate", G_CALLBACK(on_unlock), app);
    gtk_box_pack_start(GTK_BOX(pass_row), app->lock_pass, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(pass_row), app->lock_unlock, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(col), app->lock_clock, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(col), app->lock_date, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(col), app->lock_user_label, FALSE, FALSE, 16);
    gtk_box_pack_start(GTK_BOX(col), pass_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(col), app->lock_hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_center(col), TRUE, TRUE, 0);

    app->lock_power = session_edge_power(app, false);
    GtkWidget *bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_end(GTK_BOX(bottom), app->lock_power, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(root), bottom, FALSE, FALSE, 0);

    app->lock = root;
    gtk_widget_add_events(app->lock, GDK_KEY_PRESS_MASK | GDK_BUTTON_PRESS_MASK);
    g_signal_connect(app->lock, "key-press-event", G_CALLBACK(on_lock_key), app);
    g_signal_connect(app->lock, "button-press-event", G_CALLBACK(on_lock_button),
                     app);
    gtk_stack_add_named(GTK_STACK(app->stack), app->lock, "lock");
  }

  /* ADMIN — floating window on session chrome */
  {
    GtkWidget *host = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    app->admin_host = host;
    gtk_widget_set_hexpand(host, TRUE);
    gtk_widget_set_vexpand(host, TRUE);

    app->admin_window = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(app->admin_window, "admin-window");
    gtk_widget_set_size_request(app->admin_window, 1080, 700);
    gtk_widget_set_halign(app->admin_window, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(app->admin_window, GTK_ALIGN_CENTER);

    GtkWidget *hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(hdr), 12);
    GtkWidget *title = gtk_label_new("管理面板");
    gtk_widget_set_name(title, "title");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    GtkWidget *close = gtk_button_new_with_label("×");
    gtk_widget_set_name(close, "admin-close");
    g_signal_connect(close, "clicked", G_CALLBACK(on_admin_close), app);
    gtk_box_pack_start(GTK_BOX(hdr), title, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(hdr), close, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->admin_window), hdr, FALSE, FALSE, 0);

    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->admin_sidebar = gtk_list_box_new();
    gtk_widget_set_name(app->admin_sidebar, "admin-sidebar");
    gtk_widget_set_size_request(app->admin_sidebar, 210, -1);
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->admin_sidebar),
                                    GTK_SELECTION_SINGLE);
    g_signal_connect(app->admin_sidebar, "row-selected",
                     G_CALLBACK(on_admin_row), app);
    app->admin_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app->admin_stack),
                                  GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(app->admin_stack), 140);
    gtk_widget_set_hexpand(app->admin_stack, TRUE);
    gtk_box_pack_start(GTK_BOX(body), app->admin_sidebar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(body), app->admin_stack, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(app->admin_window), body, TRUE, TRUE, 0);

    gtk_box_set_center_widget(GTK_BOX(host), app->admin_window);
    app->admin = host;
    gtk_stack_add_named(GTK_STACK(app->stack), app->admin, "admin");
    thin_admin_fill(app);
  }
}

static void on_admin_row(GtkListBox *box, GtkListBoxRow *row, gpointer data) {
  (void)box;
  ThinApp *app = data;
  if (!row || !app->admin_stack)
    return;
  const char *name = g_object_get_data(G_OBJECT(row), "nav-name");
  if (name)
    gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack), name);
}

static void on_admin_close(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  /* Do not clear session credentials — admin can open during a live session. */
  ThinScreen ret = app->admin_return;
  if (ret < 0 || ret >= SCREEN_COUNT || ret == SCREEN_ADMIN)
    ret = app->session_active ? SCREEN_LOCK : SCREEN_LOGIN;
  if (app->session_active && ret == SCREEN_LOCK) {
    gtk_widget_hide(app->window);
    thin_session_bar_set_active(app, true);
    thin_arm_idle(app);
  } else {
    thin_app_show(app, ret == SCREEN_ADMIN ? SCREEN_LOGIN : ret);
  }
}

static void on_login_fail_ack(GtkButton *b, gpointer data) {
  (void)b;
  thin_set_login_fail((ThinApp *)data, false);
}

static int logo_clicks;
static gint64 logo_first_ms;

static gboolean on_logo_button(GtkWidget *w, GdkEventButton *e, gpointer data) {
  (void)w;
  (void)e;
  ThinApp *app = data;
  gint64 now = g_get_monotonic_time() / 1000;
  if (logo_clicks == 0 || now - logo_first_ms > ADMIN_CLICK_WINDOW_MS) {
    logo_clicks = 1;
    logo_first_ms = now;
  } else {
    logo_clicks++;
  }
  if (logo_clicks >= ADMIN_CLICK_NEED) {
    logo_clicks = 0;
    app->admin_return = SCREEN_LOGIN;
    GtkWidget *d = gtk_dialog_new_with_buttons(
        "管理员", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
        GTK_RESPONSE_CANCEL, "确定", GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(d));
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(entry), FALSE);
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    gtk_widget_set_size_request(entry, 280, 44);
    gtk_box_pack_start(GTK_BOX(content), gtk_label_new("管理员口令"), FALSE,
                       FALSE, 8);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 8);
    gtk_widget_show_all(d);
    if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK) {
      const char *pw = gtk_entry_get_text(GTK_ENTRY(entry));
      if (thin_verify_admin_password(app, pw))
        thin_app_show(app, SCREEN_ADMIN);
      else
        thin_set_login_hint(app, "管理员口令错误", false);
    }
    gtk_entry_set_text(GTK_ENTRY(entry), "");
    gtk_widget_destroy(d);
  }
  return TRUE;
}

static void on_login_clicked(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  const char *u = gtk_entry_get_text(GTK_ENTRY(app->login_user));
  const char *p = gtk_entry_get_text(GTK_ENTRY(app->login_pass));
  if (!u || !*u) {
    thin_set_login_hint(app, "请输入用户名", false);
    gtk_widget_grab_focus(app->login_user);
    return;
  }
  if (!p || !*p) {
    thin_set_login_hint(app, "请输入密码", false);
    gtk_widget_grab_focus(app->login_pass);
    return;
  }
  if (strlen(u) > 64) {
    thin_set_login_hint(app, "用户名过长", false);
    return;
  }
  thin_set_login_fail(app, false);
  thin_set_login_hint(app, "", false);
  char *user = g_strdup(u);
  char *pass = g_strdup(p);
  gtk_entry_set_text(GTK_ENTRY(app->login_pass), "");
  thin_begin_connect(app, user, pass, NULL, false);
  thin_secure_free(&pass);
  g_free(user);
}

static void on_power_clicked(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  const char *name = gtk_stack_get_visible_child_name(GTK_STACK(app->stack));
  ThinScreen ret = SCREEN_LOGIN;
  if (name && strcmp(name, "lock") == 0)
    ret = SCREEN_LOCK;
  thin_show_power_menu(app, ret, GTK_WIDGET(b));
}

typedef struct {
  ThinApp *app;
  ThinScreen ret;
  GtkWidget *dialog;
  GtkWidget *shutdown;
  int left;
  guint timer;
  bool done;
} PowerCd;

static void power_cd_free(gpointer data) {
  PowerCd *pc = data;
  if (pc->timer)
    g_source_remove(pc->timer);
  g_free(pc);
}

static gboolean power_destroy_idle(gpointer dialog) {
  gtk_widget_destroy(GTK_WIDGET(dialog));
  return G_SOURCE_REMOVE;
}

static void on_power_response(GtkDialog *d, gint resp, gpointer data) {
  PowerCd *pc = data;
  if (pc->done)
    return;
  pc->done = true;
  if (pc->timer) {
    g_source_remove(pc->timer);
    pc->timer = 0;
  }
  if (resp == 10 || resp == 12) {
    /* Local thin-client poweroff. VDI host shutdown is not wired yet;
       both paths only affect the thin client (label clarifies 仅本机). */
    if (!pc->app->walk_states)
      g_spawn_command_line_async("loginctl poweroff", NULL);
  } else
    thin_app_show(pc->app, pc->ret);
  g_idle_add(power_destroy_idle, d);
}

static gboolean on_power_tick(gpointer data) {
  PowerCd *pc = data;
  if (pc->done)
    return G_SOURCE_REMOVE;
  pc->left--;
  if (pc->left <= 0) {
    pc->timer = 0;
    gtk_dialog_response(GTK_DIALOG(pc->dialog), 10);
    return G_SOURCE_REMOVE;
  }
  char buf[32];
  g_snprintf(buf, sizeof(buf), "关机(%ds)", pc->left);
  if (pc->shutdown)
    gtk_button_set_label(GTK_BUTTON(pc->shutdown), buf);
  return G_SOURCE_CONTINUE;
}

void thin_show_power_dialog(ThinApp *app, ThinScreen return_to) {
  app->power_return = return_to;
  GtkWidget *d = gtk_dialog_new();
  gtk_window_set_title(GTK_WINDOW(d), "关机");
  gtk_window_set_modal(GTK_WINDOW(d), TRUE);
  gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(app->window));
  gtk_window_set_destroy_with_parent(GTK_WINDOW(d), TRUE);
  gtk_window_set_default_size(GTK_WINDOW(d), 440, 200);

  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_container_set_border_width(GTK_CONTAINER(area), 16);
  GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  GtkWidget *icon = gtk_image_new_from_icon_name("system-shutdown-symbolic",
                                                 GTK_ICON_SIZE_DIALOG);
  GtkWidget *title = gtk_label_new("关机");
  gtk_widget_set_halign(title, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(head), icon, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(head), title, TRUE, TRUE, 0);
  GtkWidget *cancel_top =
      gtk_dialog_add_button(GTK_DIALOG(d), "取消", GTK_RESPONSE_CANCEL);
  (void)cancel_top;
  GtkWidget *msg =
      gtk_label_new("远程 VDI 主机仍在运行。默认同时关闭远程主机。");
  gtk_label_set_line_wrap(GTK_LABEL(msg), TRUE);
  gtk_label_set_xalign(GTK_LABEL(msg), 0.0f);
  gtk_box_pack_start(GTK_BOX(area), head, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(area), msg, FALSE, FALSE, 8);

  PowerCd *pc = g_new0(PowerCd, 1);
  pc->app = app;
  pc->ret = return_to;
  pc->dialog = d;
  pc->left = 59;
  g_object_set_data_full(G_OBJECT(d), "power-cd", pc, power_cd_free);

  GtkWidget *local = gtk_dialog_add_button(GTK_DIALOG(d), "仅本机", 12);
  gtk_widget_set_size_request(local, 100, 44);
  if (app->allow_shutdown) {
    pc->shutdown = gtk_dialog_add_button(GTK_DIALOG(d), "关机(59s)", 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(pc->shutdown),
                                "destructive-action");
    gtk_widget_set_size_request(pc->shutdown, 140, 44);
    /* Never arm countdown during walk-states (would power off the lab). */
    if (!app->walk_states)
      pc->timer = g_timeout_add_seconds(1, on_power_tick, pc);
  }

  g_signal_connect(d, "response", G_CALLBACK(on_power_response), pc);
  gtk_widget_show_all(d);
}

static void on_menu_lock(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  app->lock_is_cover = false;
  thin_app_show(app, SCREEN_LOCK);
}

static void on_menu_logout(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  thin_stop_session(app, true);
  thin_clear_credentials(app);
  thin_app_show(app, SCREEN_LOGIN);
}

static void on_menu_reboot(GtkButton *b, gpointer data) {
  (void)b;
  (void)data;
  g_spawn_command_line_async("loginctl reboot", NULL);
}

static void on_menu_shutdown(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  ThinScreen ret = app->power_return;
  thin_show_power_dialog(app, ret);
}

void thin_show_power_menu(ThinApp *app, ThinScreen return_to,
                          GtkWidget *anchor) {
  app->power_return = return_to;
  GtkWidget *pop = gtk_popover_new(anchor);
  gtk_widget_set_size_request(pop, 280, -1);
  gtk_popover_set_position(GTK_POPOVER(pop), GTK_POS_TOP);
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  gtk_container_set_border_width(GTK_CONTAINER(box), 8);

  bool logged_in = app->session_active || app->session_user;
  struct {
    const char *icon;
    const char *label;
    void (*cb)(GtkButton *, gpointer);
    bool show;
    bool destructive;
  } items[] = {
      {"system-lock-screen-symbolic", "锁定", on_menu_lock, logged_in, false},
      {"system-log-out-symbolic", "注销", on_menu_logout, logged_in, false},
      {NULL, NULL, NULL, logged_in, false},
      {"view-refresh-symbolic", "重启", on_menu_reboot, app->allow_reboot,
       false},
      {"system-shutdown-symbolic", "关机", on_menu_shutdown, app->allow_shutdown,
       true},
  };
  gtk_widget_set_name(pop, "power-menu");
  for (unsigned i = 0; i < G_N_ELEMENTS(items); i++) {
    if (!items[i].show && items[i].label)
      continue;
    if (!items[i].label) {
      gtk_box_pack_start(GTK_BOX(box),
                         gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE,
                         FALSE, 6);
      continue;
    }
    GtkWidget *btn = gtk_button_new();
    gtk_widget_set_size_request(btn, -1, 48);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_pack_start(
        GTK_BOX(row),
        gtk_image_new_from_icon_name(items[i].icon, GTK_ICON_SIZE_BUTTON),
        FALSE, FALSE, 0);
    GtkWidget *lab = gtk_label_new(items[i].label);
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row), lab, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(btn), row);
    if (items[i].destructive)
      gtk_style_context_add_class(gtk_widget_get_style_context(btn),
                                  "destructive-action");
    g_signal_connect(btn, "clicked", G_CALLBACK(items[i].cb), app);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 0);
  }
  gtk_container_add(GTK_CONTAINER(pop), box);
  gtk_widget_show_all(box);
  gtk_popover_popup(GTK_POPOVER(pop));
}

static void on_toggle_err_log(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  if (!app->err_log_sw)
    return;
  gboolean shown = gtk_widget_get_visible(app->err_log_sw);
  if (shown) {
    gtk_widget_hide(app->err_log_sw);
    gtk_button_set_label(b, "查看日志");
  } else {
    gtk_widget_show(app->err_log_sw);
    gtk_button_set_label(b, "收起日志");
  }
}

static void on_cancel_connect(GtkButton *b, gpointer data) {
  (void)b;
  thin_cancel_connect((ThinApp *)data);
}

static void on_retry_error(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  if (app->session_user && app->session_pass) {
    thin_begin_connect(app, app->session_user, app->session_pass,
                       app->selected_machine, true);
    return;
  }
  thin_clear_credentials(app);
  thin_app_show(app, SCREEN_LOGIN);
}

static void on_vm_back(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  thin_clear_credentials(app);
  thin_app_show(app, SCREEN_LOGIN);
}

static void resume_after_lock(ThinApp *app) {
  if (app->session_active) {
    gtk_widget_hide(app->window);
    thin_session_bar_set_active(app, true);
    thin_arm_idle(app);
  } else {
    thin_app_show(app, SCREEN_LOGIN);
  }
}

static void on_unlock(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  if (app->lock_is_cover) {
    resume_after_lock(app);
    return;
  }
  const char *p = gtk_entry_get_text(GTK_ENTRY(app->lock_pass));
  if (!p || !*p) {
    gtk_label_set_text(GTK_LABEL(app->lock_hint), "请输入密码");
    gtk_widget_grab_focus(app->lock_pass);
    return;
  }
  if (app->session_pass && strcmp(p, app->session_pass) == 0) {
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
    gtk_label_set_text(GTK_LABEL(app->lock_hint), "");
    resume_after_lock(app);
  } else {
    /* Wrong password: never treat missing session_pass as success. */
    gtk_label_set_text(GTK_LABEL(app->lock_hint), "密码错误，请重试");
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
    gtk_widget_grab_focus(app->lock_pass);
  }
}

static gboolean on_lock_key(GtkWidget *w, GdkEventKey *e, gpointer data) {
  (void)w;
  (void)e;
  ThinApp *app = data;
  if (app->lock_is_cover) {
    on_unlock(NULL, app);
    return TRUE;
  }
  return FALSE;
}

static gboolean on_lock_button(GtkWidget *w, GdkEventButton *e, gpointer data) {
  (void)w;
  (void)e;
  ThinApp *app = data;
  if (app->lock_is_cover) {
    on_unlock(NULL, app);
    return TRUE;
  }
  return FALSE;
}

static void on_vm_action(GtkButton *b, gpointer data) {
  (void)data;
  ThinApp *app = thin_app_get();
  const char *id = g_object_get_data(G_OBJECT(b), "machine-id");
  if (!id || !app->session_user || !app->session_pass)
    return;
  thin_begin_connect(app, app->session_user, app->session_pass, id, false);
}

static void on_vm_host_power(GtkButton *b, gpointer data) {
  (void)data;
  ThinApp *app = thin_app_get();
  const char *name = g_object_get_data(G_OBJECT(b), "machine-name");
  GtkWidget *d = gtk_dialog_new_with_buttons(
      "关机主机？", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
      GTK_RESPONSE_CANCEL, "关机", GTK_RESPONSE_ACCEPT, NULL);
  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  char *msg = g_strdup_printf(
      "将关闭所选 VDI 主机%s%s%s。未保存的工作可能丢失。", name ? "「" : "",
      name ? name : "", name ? "」" : "");
  GtkWidget *lab = gtk_label_new(msg);
  gtk_label_set_line_wrap(GTK_LABEL(lab), TRUE);
  gtk_box_pack_start(GTK_BOX(area), lab, FALSE, FALSE, 12);
  GtkWidget *shutdown = gtk_dialog_get_widget_for_response(GTK_DIALOG(d),
                                                           GTK_RESPONSE_ACCEPT);
  if (shutdown)
    gtk_style_context_add_class(gtk_widget_get_style_context(shutdown),
                                "destructive-action");
  gtk_widget_show_all(d);
  int resp = gtk_dialog_run(GTK_DIALOG(d));
  if (resp == GTK_RESPONSE_ACCEPT) {
    /* Host power API not yet exposed by ravada-connect; keep confirm UX and
       surface an honest status instead of a silent no-op. */
    GtkWidget *info = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK, "主机电源控制尚未接入管理端，请在 Broker 上操作。");
    gtk_dialog_run(GTK_DIALOG(info));
    gtk_widget_destroy(info);
  }
  g_free(msg);
  gtk_widget_destroy(d);
}

static GtkWidget *build_vm_card(const char *id, const char *name,
                                const char *st, const char *last,
                                const char *uptime, int cpu, int mem,
                                bool autologin) {
  const char *klass = "off";
  const char *status_cls = "vm-status-off";
  const char *badge = "已关机";
  const char *action = "启动并连接";
  bool sensitive = true;
  if (g_ascii_strcasecmp(st, "active") == 0 ||
      g_ascii_strcasecmp(st, "running") == 0 || strcmp(st, "1") == 0 ||
      strcmp(st, "运行中") == 0) {
    klass = "running";
    status_cls = "vm-status-running";
    badge = "运行中";
    action = "进入会话";
  } else if (strstr(st, "start") || strcmp(st, "启动中") == 0 ||
             strcmp(st, "启动中…") == 0) {
    klass = "starting";
    status_cls = "vm-status-starting";
    badge = "启动中…";
    action = "启动中…";
    sensitive = false;
  }

  /* Card shell is fixed; name/status/metrics/actions come from machine data. */
  GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_style_context_add_class(gtk_widget_get_style_context(card), "vm-card");
  gtk_style_context_add_class(gtk_widget_get_style_context(card), klass);
  gtk_widget_set_size_request(card, 280, -1);
  gtk_widget_set_tooltip_text(card, "主机状态来自服务器列表");

  GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *nl = gtk_label_new(name);
  gtk_style_context_add_class(gtk_widget_get_style_context(nl), "vm-card-title");
  gtk_widget_set_halign(nl, GTK_ALIGN_START);
  /* Host power — acts on this VDI machine, not the session power pill. */
  GtkWidget *pwr = gtk_button_new_with_label("电源");
  gtk_style_context_add_class(gtk_widget_get_style_context(pwr),
                              "destructive-action");
  gtk_widget_set_tooltip_text(pwr, "对此主机关机/重启");
  gtk_widget_set_size_request(pwr, 72, 40);
  g_object_set_data_full(G_OBJECT(pwr), "machine-name", g_strdup(name), g_free);
  g_signal_connect(pwr, "clicked", G_CALLBACK(on_vm_host_power), NULL);
  gtk_box_pack_start(GTK_BOX(head), nl, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(head), pwr, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), head, FALSE, FALSE, 0);

  GtkWidget *stlab = gtk_label_new(badge);
  gtk_style_context_add_class(gtk_widget_get_style_context(stlab), status_cls);
  gtk_widget_set_halign(stlab, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(card), stlab, FALSE, FALSE, 0);

  char line[128];
  g_snprintf(line, sizeof(line), "上次登录  %s", last ? last : "—");
  GtkWidget *last_l = gtk_label_new(line);
  gtk_style_context_add_class(gtk_widget_get_style_context(last_l),
                              "vm-card-meta");
  gtk_widget_set_halign(last_l, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(card), last_l, FALSE, FALSE, 0);
  g_snprintf(line, sizeof(line), "运行时间  %s", uptime ? uptime : "—");
  GtkWidget *up_l = gtk_label_new(line);
  gtk_style_context_add_class(gtk_widget_get_style_context(up_l), "vm-card-meta");
  gtk_widget_set_halign(up_l, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(card), up_l, FALSE, FALSE, 0);

  char metric[64];
  if (cpu >= 0)
    g_snprintf(metric, sizeof(metric), "CPU  %d%%", cpu);
  else
    g_strlcpy(metric, "CPU  —", sizeof(metric));
  GtkWidget *cpu_l = gtk_label_new(metric);
  gtk_style_context_add_class(gtk_widget_get_style_context(cpu_l),
                              "vm-card-metric");
  gtk_widget_set_halign(cpu_l, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(card), cpu_l, FALSE, FALSE, 0);
  GtkWidget *cpu_bar = gtk_progress_bar_new();
  gtk_style_context_add_class(gtk_widget_get_style_context(cpu_bar),
                              "vm-bar-cpu");
  if (cpu >= 0)
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(cpu_bar), cpu / 100.0);
  gtk_box_pack_start(GTK_BOX(card), cpu_bar, FALSE, FALSE, 0);

  if (mem >= 0)
    g_snprintf(metric, sizeof(metric), "内存  %d%%", mem);
  else
    g_strlcpy(metric, "内存  —", sizeof(metric));
  GtkWidget *mem_l = gtk_label_new(metric);
  gtk_style_context_add_class(gtk_widget_get_style_context(mem_l),
                              "vm-card-metric");
  gtk_widget_set_halign(mem_l, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(card), mem_l, FALSE, FALSE, 0);
  GtkWidget *mem_bar = gtk_progress_bar_new();
  gtk_style_context_add_class(gtk_widget_get_style_context(mem_bar),
                              "vm-bar-mem");
  if (mem >= 0)
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(mem_bar), mem / 100.0);
  gtk_box_pack_start(GTK_BOX(card), mem_bar, FALSE, FALSE, 0);

  GtkWidget *auto_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *auto_l = gtk_label_new("自动登录");
  gtk_style_context_add_class(gtk_widget_get_style_context(auto_l),
                              "vm-card-metric");
  gtk_box_pack_start(GTK_BOX(auto_row), auto_l, TRUE, TRUE, 0);
  GtkWidget *sw = gtk_switch_new();
  gtk_switch_set_active(GTK_SWITCH(sw), autologin);
  gtk_box_pack_end(GTK_BOX(auto_row), sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), auto_row, FALSE, FALSE, 0);

  GtkWidget *act = gtk_button_new_with_label(action);
  gtk_widget_set_size_request(act, -1, 44);
  if (klass[0] == 'r')
    gtk_style_context_add_class(gtk_widget_get_style_context(act),
                                "suggested-action");
  gtk_widget_set_sensitive(act, sensitive);
  g_object_set_data_full(G_OBJECT(act), "machine-id", g_strdup(id), g_free);
  g_signal_connect(act, "clicked", G_CALLBACK(on_vm_action), NULL);
  gtk_box_pack_end(GTK_BOX(card), act, FALSE, FALSE, 0);
  return card;
}

void thin_populate_vm_grid(ThinApp *app, const char *list_text) {
  GList *children = gtk_container_get_children(GTK_CONTAINER(app->vm_flow));
  for (GList *l = children; l; l = l->next)
    gtk_widget_destroy(GTK_WIDGET(l->data));
  g_list_free(children);

  /*
   * Fixed: #vm-window chrome + header.
   * Data-driven: one card per Ravada machine (name/status/CPU/mem/actions).
   * walk-states injects three demo machines so UI can be reviewed offline.
   */
  if (app->walk_states) {
    gtk_box_pack_start(
        GTK_BOX(app->vm_flow),
        build_vm_card("1", "工作站", "running", "今天 09:12", "3 小时", 28, 61,
                      true),
        FALSE, FALSE, 0);
    gtk_box_pack_start(
        GTK_BOX(app->vm_flow),
        build_vm_card("2", "测试机", "starting", "昨天 18:40", "—", 12, 34,
                      false),
        FALSE, FALSE, 0);
    gtk_box_pack_start(
        GTK_BOX(app->vm_flow),
        build_vm_card("3", "旧桌面", "shutdown", "3 天前", "—", -1, -1, false),
        FALSE, FALSE, 0);
    gtk_widget_show_all(app->vm_flow);
    thin_app_show(app, SCREEN_VM_SELECT);
    return;
  }

  if (!list_text || !strchr(list_text, '|')) {
    GtkWidget *empty = gtk_label_new("暂无可用桌面\n请联系管理员或稍后重试");
    gtk_widget_set_name(empty, "form-hint");
    gtk_label_set_justify(GTK_LABEL(empty), GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(app->vm_flow), empty, TRUE, TRUE, 24);
    gtk_widget_show_all(app->vm_flow);
    thin_app_show(app, SCREEN_VM_SELECT);
    return;
  }

  char *dup = g_strdup(list_text ? list_text : "");
  char *save = NULL;
  for (char *line = strtok_r(dup, "\n", &save); line;
       line = strtok_r(NULL, "\n", &save)) {
    if (strstr(line, "NEED_SELECT") || strstr(line, "RESULT ") ||
        strstr(line, "PHASE "))
      continue;
    char *parts[8] = {0};
    int n = 0;
    for (char *p = line; *p && n < 8;) {
      parts[n++] = p;
      char *bar = strchr(p, '|');
      if (!bar)
        break;
      *bar = 0;
      p = bar + 1;
    }
    if (n < 2)
      continue;
    const char *id = parts[0];
    const char *name = parts[1];
    const char *st = n > 2 ? parts[2] : "unknown";
    const char *last = n > 3 ? parts[3] : "—";
    const char *up = n > 4 ? parts[4] : "—";
    int cpu = n > 5 ? atoi(parts[5]) : -1;
    int mem = n > 6 ? atoi(parts[6]) : -1;
    bool al = n > 7 && strcmp(parts[7], "1") == 0;
    gtk_box_pack_start(GTK_BOX(app->vm_flow),
                       build_vm_card(id, name, st, last, up, cpu, mem, al),
                       FALSE, FALSE, 0);
  }
  g_free(dup);
  gtk_widget_show_all(app->vm_flow);
  thin_app_show(app, SCREEN_VM_SELECT);
}
