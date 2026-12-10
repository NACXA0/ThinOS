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
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    app->err_title = gtk_label_new("错误");
    gtk_widget_set_name(app->err_title, "title");
    app->err_body = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->err_body), TRUE);
    app->err_contact = gtk_label_new("");
    app->err_retry = gtk_button_new_with_label("重试");
    gtk_widget_set_size_request(app->err_retry, 160, 44);
    g_signal_connect(app->err_retry, "clicked", G_CALLBACK(on_retry_error),
                     app);
    gtk_box_pack_start(GTK_BOX(box), app->err_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->err_body, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->err_contact, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->err_retry, FALSE, FALSE, 0);
    app->error = make_center(box);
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
    app->admin_notebook = gtk_notebook_new();
    gtk_box_pack_start(GTK_BOX(box), top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), app->admin_notebook, TRUE, TRUE, 0);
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

void thin_show_power_dialog(ThinApp *app, ThinScreen return_to) {
  app->power_return = return_to;
  GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
                                        GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE,
                                        "%s", "选择操作");
  if (app->allow_shutdown)
    gtk_dialog_add_button(GTK_DIALOG(d), "关机", 10);
  if (app->allow_reboot)
    gtk_dialog_add_button(GTK_DIALOG(d), "重启", 11);
  gtk_dialog_add_button(GTK_DIALOG(d), "取消", GTK_RESPONSE_CANCEL);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  gtk_widget_destroy(d);
  if (r == 10)
    g_spawn_command_line_async("loginctl poweroff", NULL);
  else if (r == 11)
    g_spawn_command_line_async("loginctl reboot", NULL);
  else
    thin_app_show(app, return_to);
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
