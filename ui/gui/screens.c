#include "app.h"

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

static GtkWidget *make_center(GtkWidget *child) {
  GtkWidget *align = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign(child, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(child, GTK_ALIGN_CENTER);
  gtk_box_set_center_widget(GTK_BOX(align), child);
  gtk_widget_set_hexpand(align, TRUE);
  gtk_widget_set_vexpand(align, TRUE);
  return align;
}

static GtkWidget *labeled_entry(const char *label, GtkWidget **entry_out,
                                bool password) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
  GtkWidget *l = gtk_label_new(label);
  gtk_widget_set_halign(l, GTK_ALIGN_START);
  GtkWidget *e = gtk_entry_new();
  if (password)
    gtk_entry_set_visibility(GTK_ENTRY(e), FALSE);
  gtk_widget_set_size_request(e, 320, 44);
  gtk_box_pack_start(GTK_BOX(box), l, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), e, FALSE, FALSE, 0);
  *entry_out = e;
  return box;
}

static GtkWidget *qs_tile(const char *title, const char *value, bool on) {
  GtkWidget *btn = gtk_button_new();
  gtk_widget_set_size_request(btn, 148, 72);
  if (on)
    gtk_style_context_add_class(gtk_widget_get_style_context(btn), "qs-on");
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  gtk_container_set_border_width(GTK_CONTAINER(box), 4);
  GtkWidget *t = gtk_label_new(title);
  gtk_widget_set_halign(t, GTK_ALIGN_START);
  GtkWidget *v = gtk_label_new(value);
  gtk_widget_set_halign(v, GTK_ALIGN_END);
  gtk_box_pack_start(GTK_BOX(box), t, FALSE, FALSE, 0);
  gtk_box_pack_end(GTK_BOX(box), v, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(btn), box);
  return btn;
}

/* QS skeleton: tiles match the quick-settings baseline; values are placeholders. */
static GtkWidget *make_qs_panel(void) {
  GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_container_set_border_width(GTK_CONTAINER(panel), 12);
  gtk_widget_set_size_request(panel, 340, -1);

  GtkWidget *title = gtk_label_new("本机状态");
  gtk_widget_set_halign(title, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(panel), title, FALSE, FALSE, 0);

  GtkWidget *grid = gtk_grid_new();
  gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
  gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
  gtk_grid_attach(GTK_GRID(grid), qs_tile("网络", "12ms", true), 0, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(grid), qs_tile("蓝牙", "3", true), 1, 0, 1, 1);
  gtk_grid_attach(GTK_GRID(grid), qs_tile("音频", "72%", false), 0, 1, 1, 1);
  gtk_grid_attach(GTK_GRID(grid), qs_tile("画面", "平衡", false), 1, 1, 1, 1);
  gtk_box_pack_start(GTK_BOX(panel), grid, FALSE, FALSE, 4);

  GtkWidget *frame = gtk_frame_new("负载");
  GtkWidget *load = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_container_set_border_width(GTK_CONTAINER(load), 8);
  gtk_widget_set_size_request(load, -1, 44);
  const char *stats[] = {"处理器 18%", "内存 64%", "电源 78%"};
  for (int i = 0; i < 3; i++)
    gtk_box_pack_start(GTK_BOX(load), gtk_label_new(stats[i]), TRUE, TRUE, 4);
  gtk_container_add(GTK_CONTAINER(frame), load);
  gtk_box_pack_start(GTK_BOX(panel), frame, FALSE, FALSE, 4);

  GtkWidget *osk = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_size_request(osk, -1, 44);
  gtk_box_pack_start(GTK_BOX(osk), gtk_label_new("屏幕键盘"), TRUE, TRUE, 8);
  GtkWidget *sw = gtk_switch_new();
  gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
  gtk_box_pack_end(GTK_BOX(osk), sw, FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(panel), osk, FALSE, FALSE, 4);
  return panel;
}

/* Top-right status strip. GtkMenuButton toggles the QS popover. */
static GtkWidget *make_status_band(void) {
  GtkWidget *btn = gtk_menu_button_new();
  gtk_widget_set_name(btn, "status-band");
  gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
  gtk_widget_set_size_request(btn, -1, 44);

  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  const char *items[] = {"音量 72%", "平衡", "蓝牙 3", "网络 12ms", "电源 78%"};
  for (int i = 0; i < 5; i++)
    gtk_box_pack_start(GTK_BOX(box), gtk_label_new(items[i]), FALSE, FALSE, 4);
  gtk_container_add(GTK_CONTAINER(btn), box);

  GtkWidget *pop = gtk_popover_new(btn);
  gtk_widget_set_name(pop, "qs-panel");
  gtk_popover_set_position(GTK_POPOVER(pop), GTK_POS_BOTTOM);
  GtkWidget *panel = make_qs_panel();
  gtk_container_add(GTK_CONTAINER(pop), panel);
  gtk_widget_show_all(panel);
  gtk_menu_button_set_popover(GTK_MENU_BUTTON(btn), pop);
  gtk_popover_set_position(GTK_POPOVER(pop), GTK_POS_BOTTOM);
  return btn;
}

void thin_app_show(ThinApp *app, ThinScreen s) {
  const char *names[] = {"splash", "login",  "connecting", "vm_select",
                         "error",  "lock",   "admin"};
  if (s < 0 || s >= SCREEN_COUNT)
    return;
  gtk_stack_set_visible_child_name(GTK_STACK(app->stack), names[s]);
  if (s == SCREEN_LOGIN || (s == SCREEN_LOCK && !app->session_active))
    thin_arm_idle(app);
  else if (s == SCREEN_LOCK && app->session_active)
    thin_disarm_idle(app); /* re-armed after unlock */
  else if (s != SCREEN_CONNECTING && !app->session_active)
    thin_disarm_idle(app);
  if (s == SCREEN_LOCK)
    thin_update_clocks(app);
  if (s != SCREEN_SPLASH)
    gtk_widget_show(app->window);
}

void thin_build_screens(ThinApp *app) {
  app->stack = gtk_stack_new();
  gtk_stack_set_transition_type(GTK_STACK(app->stack),
                                GTK_STACK_TRANSITION_TYPE_NONE);

  /* SPLASH */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 24);
    GtkWidget *logo = gtk_label_new("ThinOS");
    gtk_widget_set_name(logo, "logo");
    GtkWidget *msg = gtk_label_new("正在连接服务器…");
    app->login_builtin_note = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(box), logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), msg, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->login_builtin_note, FALSE, FALSE, 0);
    app->splash = make_center(box);
    gtk_stack_add_named(GTK_STACK(app->stack), app->splash, "splash");
  }

  /* LOGIN */
  {
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);

    app->login_logo = gtk_event_box_new();
    GtkWidget *logo_l = gtk_label_new("ThinOS");
    gtk_widget_set_name(logo_l, "logo");
    gtk_container_add(GTK_CONTAINER(app->login_logo), logo_l);
    g_signal_connect(app->login_logo, "button-press-event",
                     G_CALLBACK(on_logo_button), app);

    app->login_title = gtk_label_new("登录");
    gtk_widget_set_name(app->login_title, "title");
    GtkWidget *u = labeled_entry("用户名", &app->login_user, false);
    GtkWidget *p = labeled_entry("密码", &app->login_pass, true);
    app->login_hint = gtk_label_new("");
    gtk_widget_set_name(app->login_hint, "hint-error");
    gtk_label_set_line_wrap(GTK_LABEL(app->login_hint), TRUE);

    app->login_btn = gtk_button_new_with_label("登录");
    gtk_widget_set_size_request(app->login_btn, 320, 44);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->login_btn),
                                "suggested-action");
    g_signal_connect(app->login_btn, "clicked", G_CALLBACK(on_login_clicked),
                     app);
    g_signal_connect(app->login_pass, "activate", G_CALLBACK(on_login_clicked),
                     app);

    gtk_box_pack_start(GTK_BOX(box), app->login_logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->login_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), u, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), p, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->login_hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->login_btn, FALSE, FALSE, 0);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->login_status = make_status_band();
    gtk_widget_set_halign(app->login_status, GTK_ALIGN_END);
    gtk_widget_set_valign(app->login_status, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(app->login_status, 8);
    gtk_widget_set_margin_end(app->login_status, 12);
    gtk_box_pack_end(GTK_BOX(top), app->login_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_center(box), TRUE, TRUE, 0);
    GtkWidget *bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->login_power = gtk_button_new_with_label("电源");
    gtk_widget_set_size_request(app->login_power, 88, 44);
    g_signal_connect(app->login_power, "clicked", G_CALLBACK(on_power_clicked),
                     app);
    gtk_box_pack_end(GTK_BOX(bottom), app->login_power, FALSE, FALSE, 12);
    gtk_box_pack_end(GTK_BOX(root), bottom, FALSE, FALSE, 12);
    app->login = root;
    gtk_stack_add_named(GTK_STACK(app->stack), app->login, "login");
  }

  /* CONNECTING */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->conn_spinner = gtk_spinner_new();
    gtk_widget_set_size_request(app->conn_spinner, 48, 48);
    app->conn_label = gtk_label_new("验证凭据…");
    gtk_widget_set_name(app->conn_label, "title");
    app->conn_hint = gtk_label_new("");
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
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    GtkWidget *title = gtk_label_new("选择虚拟机");
    gtk_widget_set_name(title, "title");
    app->vm_flow = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(app->vm_flow),
                                    GTK_SELECTION_NONE);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(app->vm_flow), 4);
    GtkWidget *back = gtk_button_new_with_label("返回");
    gtk_widget_set_size_request(back, 120, 44);
    g_signal_connect(back, "clicked", G_CALLBACK(on_vm_back), app);
    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 12);
    gtk_box_pack_start(GTK_BOX(box), app->vm_flow, TRUE, TRUE, 12);
    gtk_box_pack_start(GTK_BOX(box), back, FALSE, FALSE, 12);
    app->vm_select = box;
    gtk_stack_add_named(GTK_STACK(app->stack), app->vm_select, "vm_select");
  }

  /* ERROR */
  {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_name(card, "error-card");
    gtk_container_set_border_width(GTK_CONTAINER(card), 16);
    gtk_widget_set_size_request(card, 720, -1);

    app->err_title = gtk_label_new("错误");
    gtk_widget_set_name(app->err_title, "title");
    gtk_widget_set_halign(app->err_title, GTK_ALIGN_START);
    app->err_body = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->err_body), TRUE);
    gtk_label_set_xalign(GTK_LABEL(app->err_body), 0.0f);
    gtk_label_set_max_width_chars(GTK_LABEL(app->err_body), 52);
    gtk_widget_set_halign(app->err_body, GTK_ALIGN_START);
    app->err_contact = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->err_contact), 0.0f);
    gtk_widget_set_halign(app->err_contact, GTK_ALIGN_START);

    app->err_log = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->err_log), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app->err_log), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app->err_log), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(app->err_log), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(app->err_log), 10);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(app->err_log), 10);
    gtk_widget_set_name(app->err_log, "err-log");
    app->err_log_sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(app->err_log_sw),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(app->err_log_sw, TRUE);
    gtk_widget_set_size_request(app->err_log_sw, -1, 240);
    gtk_container_add(GTK_CONTAINER(app->err_log_sw), app->err_log);

    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_size_request(bar, -1, 44);
    app->err_log_toggle = gtk_button_new_with_label("收起日志");
    gtk_widget_set_size_request(app->err_log_toggle, 160, 44);
    gtk_button_set_relief(GTK_BUTTON(app->err_log_toggle), GTK_RELIEF_NONE);
    g_signal_connect(app->err_log_toggle, "clicked",
                     G_CALLBACK(on_toggle_err_log), app);
    app->err_retry = gtk_button_new_with_label("重试");
    gtk_widget_set_size_request(app->err_retry, 160, 44);
    gtk_button_set_relief(GTK_BUTTON(app->err_retry), GTK_RELIEF_NONE);
    g_signal_connect(app->err_retry, "clicked", G_CALLBACK(on_retry_error),
                     app);
    gtk_box_pack_start(GTK_BOX(bar), app->err_log_toggle, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(bar), app->err_retry, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(card), app->err_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), app->err_body, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), app->err_contact, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), app->err_log_sw, TRUE, TRUE, 4);
    gtk_box_pack_end(GTK_BOX(card), bar, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(card),
                     gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE,
                     FALSE, 0);
    app->error = make_center(card);
    gtk_stack_add_named(GTK_STACK(app->stack), app->error, "error");
  }

  /* LOCK */
  {
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->lock_clock = gtk_label_new("00:00");
    gtk_widget_set_name(app->lock_clock, "clock");
    app->lock_hint = gtk_label_new("解锁");
    GtkWidget *p = labeled_entry("密码", &app->lock_pass, true);
    app->lock_unlock = gtk_button_new_with_label("解锁");
    gtk_widget_set_size_request(app->lock_unlock, 200, 44);
    g_signal_connect(app->lock_unlock, "clicked", G_CALLBACK(on_unlock), app);
    g_signal_connect(app->lock_pass, "activate", G_CALLBACK(on_unlock), app);
    gtk_box_pack_start(GTK_BOX(box), app->lock_clock, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->lock_hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), p, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->lock_unlock, FALSE, FALSE, 0);
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->lock_status = make_status_band();
    gtk_widget_set_halign(app->lock_status, GTK_ALIGN_END);
    gtk_widget_set_valign(app->lock_status, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(app->lock_status, 8);
    gtk_widget_set_margin_end(app->lock_status, 12);
    gtk_box_pack_end(GTK_BOX(top), app->lock_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_center(box), TRUE, TRUE, 0);
    GtkWidget *bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    app->lock_power = gtk_button_new_with_label("电源");
    gtk_widget_set_size_request(app->lock_power, 88, 44);
    g_signal_connect(app->lock_power, "clicked", G_CALLBACK(on_power_clicked),
                     app);
    gtk_box_pack_end(GTK_BOX(bottom), app->lock_power, FALSE, FALSE, 12);
    gtk_box_pack_end(GTK_BOX(root), bottom, FALSE, FALSE, 12);
    app->lock = root;
    gtk_widget_add_events(app->lock, GDK_KEY_PRESS_MASK | GDK_BUTTON_PRESS_MASK);
    g_signal_connect(app->lock, "key-press-event", G_CALLBACK(on_lock_key), app);
    g_signal_connect(app->lock, "button-press-event", G_CALLBACK(on_lock_button),
                     app);
    gtk_stack_add_named(GTK_STACK(app->stack), app->lock, "lock");
  }

  /* ADMIN */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *title = gtk_label_new("管理面板");
    gtk_widget_set_name(title, "title");
    GtkWidget *back = gtk_button_new_with_label("返回");
    gtk_widget_set_size_request(back, 100, 44);
    g_signal_connect(back, "clicked", G_CALLBACK(on_vm_back), app);
    gtk_box_pack_start(GTK_BOX(top), title, TRUE, TRUE, 8);
    gtk_box_pack_end(GTK_BOX(top), back, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(box), top, FALSE, FALSE, 0);
    app->admin = box;
    gtk_stack_add_named(GTK_STACK(app->stack), app->admin, "admin");
    thin_admin_fill(app);
  }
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
    GtkWidget *d = gtk_dialog_new_with_buttons(
        "管理员", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
        GTK_RESPONSE_CANCEL, "确定", GTK_RESPONSE_OK, NULL);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(d));
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(entry), FALSE);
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
    return;
  }
  char *user = g_strdup(u);
  char *pass = g_strdup(p ? p : "");
  gtk_entry_set_text(GTK_ENTRY(app->login_pass), "");
  thin_begin_connect(app, user, pass, NULL, false);
  thin_secure_free(&pass);
  g_free(user);
}

static void on_power_clicked(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  const char *name = gtk_stack_get_visible_child_name(GTK_STACK(app->stack));
  ThinScreen ret = SCREEN_LOGIN;
  if (name && strcmp(name, "lock") == 0)
    ret = SCREEN_LOCK;
  thin_show_power_dialog(app, ret);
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
  if (pc->timer) {
    g_source_remove(pc->timer);
    pc->timer = 0;
  }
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
  if (resp == 10)
    g_spawn_command_line_async("loginctl poweroff", NULL);
  else if (resp == 11)
    g_spawn_command_line_async("loginctl reboot", NULL);
  else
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
  gtk_window_set_default_size(GTK_WINDOW(d), 440, 180);

  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_container_set_border_width(GTK_CONTAINER(area), 12);
  GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_size_request(head, -1, 44);
  GtkWidget *icon = gtk_image_new_from_icon_name("system-shutdown-symbolic",
                                                 GTK_ICON_SIZE_DIALOG);
  GtkWidget *title = gtk_label_new("关机");
  gtk_widget_set_halign(title, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(head), icon, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(head), title, FALSE, FALSE, 0);
  GtkWidget *msg = gtk_label_new("系统将在倒计时结束后关机。");
  gtk_label_set_line_wrap(GTK_LABEL(msg), TRUE);
  gtk_label_set_xalign(GTK_LABEL(msg), 0.0f);
  gtk_widget_set_halign(msg, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(area), head, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(area), msg, FALSE, FALSE, 8);

  PowerCd *pc = g_new0(PowerCd, 1);
  pc->app = app;
  pc->ret = return_to;
  pc->dialog = d;
  pc->left = 59;
  g_object_set_data_full(G_OBJECT(d), "power-cd", pc, power_cd_free);

  if (app->allow_shutdown) {
    pc->shutdown = gtk_dialog_add_button(GTK_DIALOG(d), "关机(59s)", 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(pc->shutdown),
                                "suggested-action");
    gtk_widget_set_size_request(pc->shutdown, 140, 44);
    pc->timer = g_timeout_add_seconds(1, on_power_tick, pc);
  }
  if (app->allow_reboot) {
    GtkWidget *reboot = gtk_dialog_add_button(GTK_DIALOG(d), "重启", 11);
    gtk_widget_set_size_request(reboot, 88, 44);
  }
  GtkWidget *cancel =
      gtk_dialog_add_button(GTK_DIALOG(d), "取消", GTK_RESPONSE_CANCEL);
  gtk_widget_set_size_request(cancel, 88, 44);

  g_signal_connect(d, "response", G_CALLBACK(on_power_response), pc);
  gtk_widget_show_all(d);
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
  if (app->session_pass && p && strcmp(p, app->session_pass) == 0) {
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
    resume_after_lock(app);
  } else if (!app->session_active) {
    /* idle lock on login screen: any correct? just return to login */
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
    thin_app_show(app, SCREEN_LOGIN);
  } else {
    gtk_label_set_text(GTK_LABEL(app->lock_hint), "密码错误");
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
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

static void on_vm_tile(GtkButton *b, gpointer data) {
  (void)data;
  ThinApp *app = thin_app_get();
  const char *id = g_object_get_data(G_OBJECT(b), "machine-id");
  if (!id || !app->session_user || !app->session_pass)
    return;
  thin_begin_connect(app, app->session_user, app->session_pass, id, false);
}

void thin_populate_vm_grid(ThinApp *app, const char *list_text) {
  GList *children = gtk_container_get_children(GTK_CONTAINER(app->vm_flow));
  for (GList *l = children; l; l = l->next)
    gtk_widget_destroy(GTK_WIDGET(l->data));
  g_list_free(children);

  char *dup = g_strdup(list_text ? list_text : "");
  char *save = NULL;
  for (char *line = strtok_r(dup, "\n", &save); line;
       line = strtok_r(NULL, "\n", &save)) {
    if (strstr(line, "NEED_SELECT") || strstr(line, "RESULT ") ||
        strstr(line, "PHASE "))
      continue;
    char *p1 = strchr(line, '|');
    if (!p1)
      continue;
    *p1 = 0;
    char *id = line;
    char *rest = p1 + 1;
    char *p2 = strchr(rest, '|');
    char *name = rest;
    char *st = "unknown";
    if (p2) {
      *p2 = 0;
      st = p2 + 1;
    }
    const char *badge = st;
    if (g_ascii_strcasecmp(st, "active") == 0 ||
        g_ascii_strcasecmp(st, "running") == 0 || strcmp(st, "1") == 0)
      badge = "运行中";
    else if (g_ascii_strcasecmp(st, "shutdown") == 0 ||
             g_ascii_strcasecmp(st, "off") == 0 ||
             g_ascii_strcasecmp(st, "inactive") == 0 || strcmp(st, "0") == 0)
      badge = "已关机";

    GtkWidget *btn = gtk_button_new();
    gtk_widget_set_size_request(btn, 180, 100);
    GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_pack_start(GTK_BOX(inner), gtk_label_new(name), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(inner), gtk_label_new(badge), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(btn), inner);
    g_object_set_data_full(G_OBJECT(btn), "machine-id", g_strdup(id), g_free);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_vm_tile), app);
    gtk_flow_box_insert(GTK_FLOW_BOX(app->vm_flow), btn, -1);
  }
  g_free(dup);
  gtk_widget_show_all(app->vm_flow);
  thin_app_show(app, SCREEN_VM_SELECT);
}
