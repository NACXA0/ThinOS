#include "app.h"
#include "admin_nav.h"

#include <crypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

bool thin_verify_admin_password(ThinApp *app, const char *pass) {
  if (!app->admin_password_hash || !*app->admin_password_hash)
    return false;
  if (!pass)
    return false;
  char *hash = crypt(pass, app->admin_password_hash);
  if (!hash)
    return false;
  return strcmp(hash, app->admin_password_hash) == 0;
}

static char *run_capture(const char *cmd) {
  FILE *p = popen(cmd, "r");
  if (!p)
    return g_strdup("(失败)");
  GString *s = g_string_new(NULL);
  char buf[512];
  while (fgets(buf, sizeof(buf), p))
    g_string_append(s, buf);
  pclose(p);
  return g_string_free(s, FALSE);
}

static int run_capture_status(const char *cmd, char **out) {
  FILE *p = popen(cmd, "r");
  if (!p) {
    if (out)
      *out = g_strdup("无法启动探测");
    return -1;
  }
  GString *s = g_string_new(NULL);
  char buf[512];
  while (fgets(buf, sizeof(buf), p))
    g_string_append(s, buf);
  int st = pclose(p);
  if (out)
    *out = g_string_free(s, FALSE);
  else
    g_string_free(s, TRUE);
  if (st == -1)
    return -1;
  if (WIFEXITED(st))
    return WEXITSTATUS(st);
  return -1;
}

static void brief_probe_text(char *s) {
  if (!s)
    return;
  g_strstrip(s);
  for (char *p = s; *p; p++) {
    if (*p == '\n' || *p == '\r' || *p == '\t')
      *p = ' ';
  }
  if (strlen(s) > 80)
    s[80] = '\0';
}

static GtkWidget *scrolled_text(const char *text) {
  GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC,
                                 GTK_POLICY_AUTOMATIC);
  GtkWidget *tv = gtk_text_view_new();
  gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
  gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD_CHAR);
  GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
  gtk_text_buffer_set_text(buf, text ? text : "", -1);
  gtk_container_add(GTK_CONTAINER(sw), tv);
  return sw;
}

static void on_bt_scan(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  char *out = run_capture("/usr/local/thinos/bin/thinos-bt-pair --scan 2>/dev/null");
  GtkWidget *d = gtk_dialog_new_with_buttons(
      "蓝牙设备", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "关闭",
      GTK_RESPONSE_CLOSE, NULL);
  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  GtkWidget *list = gtk_list_box_new();
  char *dup = g_strdup(out ? out : "");
  char *save = NULL;
  for (char *line = strtok_r(dup, "\n", &save); line;
       line = strtok_r(NULL, "\n", &save)) {
    GtkWidget *row = gtk_label_new(line);
    gtk_widget_set_halign(row, GTK_ALIGN_START);
    gtk_list_box_insert(GTK_LIST_BOX(list), row, -1);
    g_object_set_data_full(G_OBJECT(row), "mac", g_strdup(line), g_free);
  }
  g_free(dup);
  free(out);
  gtk_box_pack_start(GTK_BOX(area), list, TRUE, TRUE, 8);
  GtkWidget *pair = gtk_button_new_with_label("配对选中");
  gtk_widget_set_size_request(pair, 160, 44);
  gtk_box_pack_start(GTK_BOX(area), pair, FALSE, FALSE, 8);
  gtk_widget_show_all(d);
  /* simple: pair first line if any — user selects via list */
  g_signal_connect_swapped(pair, "clicked", G_CALLBACK(gtk_dialog_response), d);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  if (r == GTK_RESPONSE_OK || r == GTK_RESPONSE_CLOSE) {
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(list));
    if (row) {
      GtkWidget *child = gtk_bin_get_child(GTK_BIN(row));
      const char *line = gtk_label_get_text(GTK_LABEL(child));
      char mac[32] = {0};
      sscanf(line, "%31[^|]", mac);
      if (mac[0]) {
        char cmd[128];
        snprintf(cmd, sizeof(cmd),
                 "/usr/local/thinos/bin/thinos-bt-pair --pair '%s'", mac);
        g_spawn_command_line_async(cmd, NULL);
      }
    }
  }
  gtk_widget_destroy(d);
}

static void write_mac_overlay(const char *json_fragment) {
  const char *path = "/var/lib/thinos/config.mac.json";
  char *existing = thin_read_file(path);
  char cmd[1024];
  if (existing && *existing) {
    snprintf(cmd, sizeof(cmd),
             "jq -s '.[0] * .[1]' '%s' <(echo '%s') > '%s.tmp' && mv '%s.tmp' "
             "'%s'",
             path, json_fragment, path, path, path);
    /* avoid process substitution portability — use temp */
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "/run/thinos/overlay-%d.json", getpid());
    FILE *f = fopen(tmp, "w");
    if (f) {
      fputs(json_fragment, f);
      fclose(f);
      snprintf(cmd, sizeof(cmd),
               "jq -s '.[0] * .[1]' '%s' '%s' > '%s.tmp' && mv '%s.tmp' '%s'",
               path, tmp, path, path, path);
      system(cmd);
      unlink(tmp);
    }
  } else {
    FILE *f = fopen(path, "w");
    if (f) {
      fputs(json_fragment, f);
      fclose(f);
    }
  }
  free(existing);
  system("/usr/local/thinos/bin/thinos-fetch-config >/dev/null 2>&1 || true");
  /* merge only: call merge via sourcing is hard; write and jq merge in shell
     helper */
  system("bash -c 'source /usr/local/thinos/lib/config.sh; merge_configs' "
         ">/dev/null 2>&1 || true");
}

static void on_profile(GtkButton *b, gpointer data) {
  const char *prof = g_object_get_data(G_OBJECT(b), "profile");
  ThinApp *app = data;
  char frag[128];
  snprintf(frag, sizeof(frag), "{\"default_profile\":\"%s\"}", prof);
  write_mac_overlay(frag);
  thin_banner_persist_hint(app->window);
  free(app->default_profile);
  app->default_profile = g_strdup(prof);
}

static void on_power_policy(GtkToggleButton *b, gpointer data) {
  ThinApp *app = data;
  const char *key = g_object_get_data(G_OBJECT(b), "key");
  gboolean on = gtk_toggle_button_get_active(b);
  char frag[128];
  snprintf(frag, sizeof(frag), "{\"%s\":%s}", key, on ? "true" : "false");
  write_mac_overlay(frag);
  if (strcmp(key, "allow_shutdown") == 0)
    app->allow_shutdown = on;
  if (strcmp(key, "allow_reboot") == 0)
    app->allow_reboot = on;
  thin_apply_power_visibility(app);
  thin_banner_persist_hint(app->window);
}

static void on_idle_minutes(GtkSpinButton *s, gpointer data) {
  ThinApp *app = data;
  int minutes = gtk_spin_button_get_value_as_int(s);
  app->idle_minutes = minutes;
  char frag[64];
  snprintf(frag, sizeof(frag), "{\"idle_minutes\":%d}", minutes);
  write_mac_overlay(frag);
  thin_banner_persist_hint(app->window);
}

static void on_install(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  char *list = run_capture("/usr/local/thinos/bin/thinos-install --list");
  GtkWidget *d = gtk_dialog_new_with_buttons(
      "安装到磁盘", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
      GTK_RESPONSE_CANCEL, "继续", GTK_RESPONSE_OK, NULL);
  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  gtk_box_pack_start(GTK_BOX(area), scrolled_text(list), TRUE, TRUE, 8);
  GtkWidget *entry = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "目标盘名，如 sda");
  gtk_widget_set_size_request(entry, 200, 44);
  gtk_box_pack_start(GTK_BOX(area), entry, FALSE, FALSE, 4);
  GtkWidget *confirm = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(confirm), "输入容量 GB 整数确认");
  gtk_widget_set_size_request(confirm, 200, 44);
  gtk_box_pack_start(GTK_BOX(area), confirm, FALSE, FALSE, 4);
  gtk_widget_show_all(d);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  if (r == GTK_RESPONSE_OK) {
    const char *disk = gtk_entry_get_text(GTK_ENTRY(entry));
    const char *gb = gtk_entry_get_text(GTK_ENTRY(confirm));
    char cmd[256];
    snprintf(cmd, sizeof(cmd),
             "sudo -n /usr/local/thinos/bin/thinos-install --apply '%s' '%s'",
             disk, gb);
    int rc = system(cmd);
    GtkWidget *msg = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK, "%s",
        rc == 0 ? "安装完成" : "安装失败（检查目标盘与 sudoers）");
    gtk_dialog_run(GTK_DIALOG(msg));
    gtk_widget_destroy(msg);
  }
  gtk_widget_destroy(d);
  free(list);
}

static void add_usb_row(GtkButton *b, gpointer data) {
  (void)b;
  ThinApp *app = data;
  GtkWidget *d = gtk_dialog_new_with_buttons(
      "添加 USB", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
      GTK_RESPONSE_CANCEL, "添加", GTK_RESPONSE_OK, NULL);
  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  GtkWidget *v = gtk_entry_new();
  GtkWidget *p = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(v), "vendor 十六进制");
  gtk_entry_set_placeholder_text(GTK_ENTRY(p), "product 十六进制");
  gtk_box_pack_start(GTK_BOX(area), v, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(area), p, FALSE, FALSE, 4);
  gtk_widget_show_all(d);
  if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK) {
    char frag[256];
    snprintf(frag, sizeof(frag),
             "{\"usb_allow\":[{\"vendor\":\"%s\",\"product\":\"%s\"}]}",
             gtk_entry_get_text(GTK_ENTRY(v)),
             gtk_entry_get_text(GTK_ENTRY(p)));
    /* merge arrays properly via jq */
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "/run/thinos/usb-%d.json", getpid());
    FILE *f = fopen(tmp, "w");
    if (f) {
      fprintf(f,
              "{\"usb_allow\":[{\"vendor\":\"%s\",\"product\":\"%s\"}]}",
              gtk_entry_get_text(GTK_ENTRY(v)),
              gtk_entry_get_text(GTK_ENTRY(p)));
      fclose(f);
      char cmd[512];
      snprintf(cmd, sizeof(cmd),
               "jq -s '.[0] as $a | .[1] as $b | $a * $b | .usb_allow = (($a.usb_"
               "allow // []) + ($b.usb_allow // []))' "
               "/var/lib/thinos/config.mac.json %s 2>/dev/null > "
               "/var/lib/thinos/config.mac.json.tmp && mv "
               "/var/lib/thinos/config.mac.json.tmp "
               "/var/lib/thinos/config.mac.json || cp %s "
               "/var/lib/thinos/config.mac.json",
               tmp, tmp);
      system(cmd);
      unlink(tmp);
      system("bash -c 'source /usr/local/thinos/lib/config.sh; merge_configs' "
             ">/dev/null 2>&1 || true");
      thin_banner_persist_hint(app->window);
    }
    (void)frag;
  }
  gtk_widget_destroy(d);
}

static void on_test_connect(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  GtkWidget *status = g_object_get_data(G_OBJECT(b), "status");
  const char *url =
      (app->ravada_url && app->ravada_url[0]) ? app->ravada_url : NULL;
  if (!status)
    return;
  if (!url) {
    gtk_label_set_text(GTK_LABEL(status), "测试失败 · 未配置 Ravada 地址");
    gtk_widget_set_name(status, "connect-fail");
    return;
  }
  gtk_label_set_text(GTK_LABEL(status), "正在测试…");
  gtk_widget_set_name(status, "connect-status");
  while (gtk_events_pending())
    gtk_main_iteration();

  char *q = g_shell_quote(url);
  char *cmd = g_strdup_printf(
      "if command -v curl >/dev/null 2>&1; then "
      "curl -sS -m 3 -o /dev/null -w 'HTTP %%{http_code}' %s 2>&1; "
      "else "
      "host=$(printf %%s %s | sed -e 's#.*://##' -e 's#[:/].*##'); "
      "ping -c 1 -W 3 \"$host\" >/dev/null 2>&1 && echo 'ping 通' || "
      "{ echo 'ping 失败'; exit 1; }; "
      "fi",
      q, q);
  char *out = NULL;
  int rc = run_capture_status(cmd, &out);
  g_free(cmd);
  g_free(q);
  brief_probe_text(out);
  bool ok = rc == 0;
  const char *detail = (out && out[0]) ? out : (ok ? "已响应" : "无响应");
  char *msg = g_strdup_printf("%s · %s", ok ? "测试成功" : "测试失败", detail);
  gtk_label_set_text(GTK_LABEL(status), msg);
  gtk_widget_set_name(status, ok ? "connect-ok" : "connect-fail");
  g_free(msg);
  g_free(out);
}

static gboolean destroy_later(gpointer widget) {
  gtk_widget_destroy(GTK_WIDGET(widget));
  return G_SOURCE_REMOVE;
}

static void on_bt_remove(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  const char *dev = g_object_get_data(G_OBJECT(b), "device");
  GtkWidget *row = g_object_get_data(G_OBJECT(b), "row");
  GtkWidget *d = gtk_message_dialog_new(
      GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
      GTK_BUTTONS_NONE, "%s", "移除设备？");
  gtk_window_set_title(GTK_WINDOW(d), "确认 · 移除蓝牙设备");
  char *sec = g_strdup_printf("将取消配对 %s", dev ? dev : "");
  gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", sec);
  g_free(sec);
  GtkWidget *cancel =
      gtk_dialog_add_button(GTK_DIALOG(d), "取消", GTK_RESPONSE_CANCEL);
  GtkWidget *rm =
      gtk_dialog_add_button(GTK_DIALOG(d), "移除", GTK_RESPONSE_ACCEPT);
  gtk_widget_set_size_request(cancel, 88, 44);
  gtk_widget_set_size_request(rm, 88, 44);
  gtk_style_context_add_class(gtk_widget_get_style_context(rm),
                              "destructive-action");
  gtk_widget_show_all(d);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  gtk_widget_destroy(d);
  if (r == GTK_RESPONSE_ACCEPT && row)
    g_idle_add(destroy_later, row);
}

static GtkWidget *page_frame(void) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_container_set_border_width(GTK_CONTAINER(box), 12);
  return box;
}

static GtkWidget *stub_page(const char *name) {
  GtkWidget *box = page_frame();
  char *text = g_strdup_printf("%s（占位）", name);
  GtkWidget *lab = gtk_label_new(text);
  g_free(text);
  gtk_widget_set_halign(lab, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), lab, FALSE, FALSE, 8);
  return box;
}

static GtkWidget *page_connect(ThinApp *app) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("服务器连接");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  char *url = g_strdup_printf("Ravada: %s",
                              app->ravada_url ? app->ravada_url : "");
  GtkWidget *url_l = gtk_label_new(url);
  gtk_widget_set_halign(url_l, GTK_ALIGN_START);
  gtk_label_set_selectable(GTK_LABEL(url_l), TRUE);
  gtk_box_pack_start(GTK_BOX(box), url_l, FALSE, FALSE, 4);
  g_free(url);
  GtkWidget *test = gtk_button_new_with_label("测试连接");
  gtk_widget_set_size_request(test, 200, 44);
  gtk_style_context_add_class(gtk_widget_get_style_context(test),
                              "suggested-action");
  GtkWidget *status = gtk_label_new("未测试");
  gtk_widget_set_name(status, "connect-status");
  gtk_widget_set_halign(status, GTK_ALIGN_FILL);
  gtk_label_set_xalign(GTK_LABEL(status), 0.0f);
  gtk_widget_set_hexpand(status, TRUE);
  gtk_widget_set_size_request(status, -1, 44);
  g_object_set_data(G_OBJECT(test), "status", status);
  g_signal_connect(test, "clicked", G_CALLBACK(on_test_connect), app);
  gtk_box_pack_start(GTK_BOX(box), test, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), status, FALSE, FALSE, 4);
  GtkWidget *inst = gtk_button_new_with_label("安装到磁盘 / U 盘");
  gtk_widget_set_size_request(inst, 200, 44);
  g_signal_connect(inst, "clicked", G_CALLBACK(on_install), app);
  gtk_box_pack_start(GTK_BOX(box), inst, FALSE, FALSE, 4);
  return box;
}

static GtkWidget *page_network(void) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("网络");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  char *info = run_capture(
      "echo '=== 地址 ==='; ip -br addr; echo; echo '=== 路由 ==='; ip "
      "route; echo; echo '=== 时间 ==='; timedatectl 2>/dev/null || date; "
      "echo; echo '=== 日志 ==='; journalctl -t thinos -n 30 --no-pager "
      "2>/dev/null | tail -30");
  gtk_box_pack_start(GTK_BOX(box), scrolled_text(info), TRUE, TRUE, 4);
  free(info);
  return box;
}

static GtkWidget *usb_row(const char *icon, const char *name, const char *vp,
                          bool allow) {
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_size_request(row, -1, 44);
  GtkWidget *img =
      gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON);
  gtk_widget_set_valign(img, GTK_ALIGN_CENTER);
  GtkWidget *lab = gtk_label_new(name);
  gtk_widget_set_halign(lab, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(lab), 0.0f);
  gtk_widget_set_valign(lab, GTK_ALIGN_CENTER);
  GtkWidget *mid = gtk_label_new(vp);
  gtk_widget_set_hexpand(mid, TRUE);
  gtk_widget_set_halign(mid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(mid, GTK_ALIGN_CENTER);
  GtkWidget *yes = gtk_radio_button_new_with_label(NULL, "允许");
  GtkWidget *no = gtk_radio_button_new_with_label_from_widget(
      GTK_RADIO_BUTTON(yes), "禁止");
  gtk_widget_set_valign(yes, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(no, GTK_ALIGN_CENTER);
  if (!allow)
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(no), TRUE);
  GtkWidget *choice = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_box_pack_start(GTK_BOX(choice), yes, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(choice), no, FALSE, FALSE, 0);
  gtk_widget_set_halign(choice, GTK_ALIGN_END);
  gtk_widget_set_valign(choice, GTK_ALIGN_CENTER);
  gtk_box_pack_start(GTK_BOX(row), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), lab, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), mid, TRUE, TRUE, 8);
  gtk_box_pack_end(GTK_BOX(row), choice, FALSE, FALSE, 0);
  return row;
}

static void append_usb_capture(GtkWidget *list, const char *usb) {
  if (!usb || !*usb || g_str_has_prefix(usb, "(失败)"))
    return;
  char *dup = g_strdup(usb);
  char *save = NULL;
  for (char *line = strtok_r(dup, "\n", &save); line;
       line = strtok_r(NULL, "\n", &save)) {
    g_strstrip(line);
    if (!*line)
      continue;
    char *sp = strchr(line, ' ');
    const char *name = "白名单设备";
    const char *vp = line;
    if (sp) {
      *sp = '\0';
      name = sp + 1;
      if (!*name)
        name = "白名单设备";
    }
    gtk_box_pack_start(
        GTK_BOX(list),
        usb_row("drive-removable-media-symbolic", name, vp, TRUE), FALSE,
        FALSE, 0);
  }
  g_free(dup);
}

static GtkWidget *page_usb(ThinApp *app) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("USB");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);

  GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER,
                                 GTK_POLICY_AUTOMATIC);
  gtk_widget_set_vexpand(sw, TRUE);
  GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  static const struct {
    const char *icon;
    const char *name;
    const char *vp;
    bool allow;
  } samples[] = {
      {"drive-harddisk-symbolic", "SanDisk Ultra 32GB", "0781:5581", true},
      {"camera-web-symbolic", "Logitech Webcam C920", "046d:082d", true},
      {"audio-card-symbolic", "USB Audio Device", "0d8c:0014", false},
      {"input-keyboard-symbolic", "HID 键鼠", "046d:c52b", true},
  };
  for (size_t i = 0; i < G_N_ELEMENTS(samples); i++)
    gtk_box_pack_start(GTK_BOX(list),
                       usb_row(samples[i].icon, samples[i].name, samples[i].vp,
                               samples[i].allow),
                       FALSE, FALSE, 0);
  char *usb = run_capture(
      "jq -r '.usb_allow // [] | .[] | \"\\(.vendor):\\(.product) "
      "\\(.comment // \"\")\"' /etc/thinos/config.merged.json 2>/dev/null");
  append_usb_capture(list, usb);
  free(usb);
  gtk_container_add(GTK_CONTAINER(sw), list);
  gtk_box_pack_start(GTK_BOX(box), sw, TRUE, TRUE, 4);

  GtkWidget *policy = gtk_label_new("未列出的存储设备默认禁止");
  gtk_widget_set_halign(policy, GTK_ALIGN_END);
  gtk_label_set_xalign(GTK_LABEL(policy), 1.0f);
  gtk_box_pack_start(GTK_BOX(box), policy, FALSE, FALSE, 4);

  GtkWidget *add = gtk_button_new_with_label("添加 USB 白名单项");
  gtk_widget_set_size_request(add, 200, 44);
  g_signal_connect(add, "clicked", G_CALLBACK(add_usb_row), app);
  gtk_box_pack_start(GTK_BOX(box), add, FALSE, FALSE, 4);
  return box;
}

static GtkWidget *bt_row(ThinApp *app, const char *name, const char *kind,
                         bool connected) {
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_size_request(row, -1, 44);
  const char *icon_name =
      connected ? "bluetooth-active-symbolic" : "bluetooth-symbolic";
  GtkWidget *img = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_BUTTON);
  gtk_widget_set_valign(img, GTK_ALIGN_CENTER);
  GtkWidget *n = gtk_label_new(name);
  GtkWidget *k = gtk_label_new(kind);
  gtk_widget_set_halign(n, GTK_ALIGN_START);
  gtk_widget_set_halign(k, GTK_ALIGN_START);
  gtk_widget_set_valign(n, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(k, GTK_ALIGN_CENTER);
  if (connected) {
    gtk_widget_set_name(img, "bt-connected");
    gtk_widget_set_name(n, "bt-connected");
    gtk_widget_set_name(k, "bt-connected");
  }
  GtkWidget *text = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_hexpand(text, TRUE);
  gtk_widget_set_halign(text, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(text), n, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(text), k, FALSE, FALSE, 0);
  GtkWidget *rm = gtk_button_new_with_label("移除");
  gtk_widget_set_size_request(rm, 88, 44);
  gtk_widget_set_valign(rm, GTK_ALIGN_CENTER);
  g_object_set_data_full(G_OBJECT(rm), "device", g_strdup(name), g_free);
  g_object_set_data(G_OBJECT(rm), "row", row);
  g_signal_connect(rm, "clicked", G_CALLBACK(on_bt_remove), app);
  gtk_box_pack_start(GTK_BOX(row), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), text, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(row), rm, FALSE, FALSE, 0);
  return row;
}

static GtkWidget *page_bluetooth(ThinApp *app) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("蓝牙");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  GtkWidget *sub = gtk_label_new("已配对");
  gtk_widget_set_halign(sub, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), sub, FALSE, FALSE, 4);
  static const struct {
    const char *name;
    const char *kind;
    bool connected;
  } devs[] = {
      {"Keychron K6", "键盘", true},
      {"Logitech K380", "键盘", false},
      {"MX Master 3", "鼠标", true},
      {"MX Anywhere 3", "鼠标", false},
      {"WH-1000XM5", "耳机", false},
  };
  GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  gtk_widget_set_vexpand(list, TRUE);
  for (size_t i = 0; i < G_N_ELEMENTS(devs); i++)
    gtk_box_pack_start(GTK_BOX(list),
                       bt_row(app, devs[i].name, devs[i].kind, devs[i].connected),
                       FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), list, TRUE, TRUE, 4);
  GtkWidget *scan = gtk_button_new_with_label("扫描并配对");
  gtk_widget_set_size_request(scan, 200, 44);
  g_signal_connect(scan, "clicked", G_CALLBACK(on_bt_scan), app);
  gtk_box_pack_start(GTK_BOX(box), scan, FALSE, FALSE, 4);
  return box;
}

static GtkWidget *page_power(ThinApp *app) {
  GtkWidget *box = page_frame();
  GtkWidget *s = gtk_check_button_new_with_label("允许关机");
  GtkWidget *r = gtk_check_button_new_with_label("允许重启");
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(s), app->allow_shutdown);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(r), app->allow_reboot);
  g_object_set_data(G_OBJECT(s), "key", "allow_shutdown");
  g_object_set_data(G_OBJECT(r), "key", "allow_reboot");
  g_signal_connect(s, "toggled", G_CALLBACK(on_power_policy), app);
  g_signal_connect(r, "toggled", G_CALLBACK(on_power_policy), app);
  gtk_box_pack_start(GTK_BOX(box), s, FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), r, FALSE, FALSE, 8);
  GtkWidget *idle_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_size_request(idle_row, -1, 44);
  GtkWidget *idle_l = gtk_label_new("空闲锁屏（分钟）");
  gtk_widget_set_halign(idle_l, GTK_ALIGN_START);
  gtk_widget_set_hexpand(idle_l, TRUE);
  GtkWidget *spin = gtk_spin_button_new_with_range(0, 240, 1);
  int idle = app->idle_minutes > 0 ? app->idle_minutes : 0;
  gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), idle);
  gtk_widget_set_size_request(spin, 120, 44);
  g_signal_connect(spin, "value-changed", G_CALLBACK(on_idle_minutes), app);
  gtk_box_pack_start(GTK_BOX(idle_row), idle_l, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(idle_row), spin, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), idle_row, FALSE, FALSE, 8);
  return box;
}

static GtkWidget *page_perf(ThinApp *app) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("默认场景档位（下次会话生效）");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 8);
  const char *names[] = {"office", "media", "poor"};
  const char *labels[] = {"办公", "媒体/电影", "恶劣链路"};
  for (int i = 0; i < 3; i++) {
    GtkWidget *btn = gtk_button_new_with_label(labels[i]);
    gtk_widget_set_size_request(btn, 200, 44);
    g_object_set_data(G_OBJECT(btn), "profile", (gpointer)names[i]);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_profile), app);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 4);
  }
  GtkWidget *load = gtk_label_new("负载：处理器 22% · 内存 64%");
  gtk_widget_set_halign(load, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), load, FALSE, FALSE, 8);
  return box;
}

static GtkWidget *labeled_combo(const char *title, const char **items, int n,
                                int active) {
  GtkWidget *wrap = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  GtkWidget *l = gtk_label_new(title);
  gtk_widget_set_halign(l, GTK_ALIGN_START);
  GtkWidget *c = gtk_combo_box_text_new();
  for (int i = 0; i < n; i++)
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c), items[i]);
  gtk_combo_box_set_active(GTK_COMBO_BOX(c), active);
  gtk_widget_set_size_request(c, 280, 44);
  gtk_box_pack_start(GTK_BOX(wrap), l, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(wrap), c, FALSE, FALSE, 0);
  return wrap;
}

static GtkWidget *page_sound(void) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("声音");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  GtkWidget *ol = gtk_label_new("输出音量");
  gtk_widget_set_halign(ol, GTK_ALIGN_START);
  GtkWidget *scale =
      gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_scale_set_draw_value(GTK_SCALE(scale), TRUE);
  gtk_scale_set_value_pos(GTK_SCALE(scale), GTK_POS_RIGHT);
  gtk_range_set_value(GTK_RANGE(scale), 72);
  gtk_widget_set_hexpand(scale, TRUE);
  gtk_widget_set_size_request(scale, -1, 44);
  GtkWidget *ml = gtk_label_new("麦克风测试");
  gtk_widget_set_halign(ml, GTK_ALIGN_START);
  GtkWidget *vu = gtk_progress_bar_new();
  gtk_widget_set_name(vu, "mic-vu");
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(vu), 0.55);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(vu), TRUE);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(vu), "55%");
  gtk_widget_set_hexpand(vu, TRUE);
  gtk_widget_set_size_request(vu, -1, 44);
  gtk_box_pack_start(GTK_BOX(box), ol, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), scale, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), ml, FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), vu, FALSE, FALSE, 4);
  return box;
}

static GtkWidget *page_display(void) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("画面");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  const char *orient[] = {"横屏", "竖屏", "倒置"};
  const char *res[] = {"1920×1080", "1680×1050", "1280×720", "1024×768"};
  gtk_box_pack_start(GTK_BOX(box), labeled_combo("方向", orient, 3, 0), FALSE,
                     FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), labeled_combo("分辨率", res, 4, 0), FALSE,
                     FALSE, 4);
  GtkWidget *tier = gtk_label_new("画质档位");
  gtk_widget_set_halign(tier, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), tier, FALSE, FALSE, 8);
  const char *tiers[] = {"高质量", "平衡", "性能"};
  GtkWidget *group = NULL;
  for (int i = 0; i < 3; i++) {
    GtkWidget *radio =
        group ? gtk_radio_button_new_with_label_from_widget(
                    GTK_RADIO_BUTTON(group), tiers[i])
              : gtk_radio_button_new_with_label(NULL, tiers[i]);
    group = radio;
    if (i == 1)
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio), TRUE);
    gtk_widget_set_halign(radio, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), radio, FALSE, FALSE, 2);
  }
  return box;
}

static GtkWidget *page_language(void) {
  GtkWidget *box = page_frame();
  GtkWidget *h = gtk_label_new("语言与输入");
  gtk_widget_set_halign(h, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), h, FALSE, FALSE, 4);
  const char *langs[] = {"中文", "English"};
  gtk_box_pack_start(GTK_BOX(box), labeled_combo("界面语言", langs, 2, 0),
                     FALSE, FALSE, 4);
  GtkWidget *im = gtk_label_new("输入法：中文 · 英语（美国）");
  gtk_widget_set_halign(im, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(box), im, FALSE, FALSE, 8);
  return box;
}

static GtkWidget *page_about(ThinApp *app) {
  GtkWidget *box = page_frame();
  char *ver = thin_read_file("/etc/thinos/version");
  char host[128] = {0};
  gethostname(host, sizeof(host) - 1);
  char *about = g_strdup_printf(
      "主机: %s\n%s\n界面来源: %s\nui_format: %d\n联系方式: %s\n内存可用: "
      "见 /proc/meminfo\n",
      host, ver ? ver : "unknown",
      app->ui_source ? app->ui_source : "builtin", app->ui_format_loaded,
      app->support_contact ? app->support_contact : "");
  gtk_box_pack_start(GTK_BOX(box), scrolled_text(about), TRUE, TRUE, 4);
  g_free(about);
  free(ver);
  return box;
}

static GtkWidget *make_admin_page(ThinApp *app, const char *name) {
  if (strcmp(name, "连接") == 0)
    return page_connect(app);
  if (strcmp(name, "网络") == 0)
    return page_network();
  if (strcmp(name, "USB") == 0)
    return page_usb(app);
  if (strcmp(name, "蓝牙") == 0)
    return page_bluetooth(app);
  if (strcmp(name, "声音") == 0)
    return page_sound();
  if (strcmp(name, "画面") == 0)
    return page_display();
  if (strcmp(name, "语言与输入") == 0)
    return page_language();
  if (strcmp(name, "电源") == 0)
    return page_power(app);
  if (strcmp(name, "性能") == 0)
    return page_perf(app);
  if (strcmp(name, "关于") == 0)
    return page_about(app);
  return stub_page(name);
}

static void on_admin_nav(GtkListBox *box, GtkListBoxRow *row, gpointer data) {
  (void)box;
  ThinApp *app = data;
  if (!row || !app->admin_stack)
    return;
  const char *name = g_object_get_data(G_OBJECT(row), "page");
  if (name)
    gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack), name);
}

void thin_admin_fill(ThinApp *app) {
  GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

  GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER,
                                 GTK_POLICY_AUTOMATIC);
  gtk_widget_set_size_request(sw, 188, -1);

  app->admin_sidebar = gtk_list_box_new();
  gtk_widget_set_name(app->admin_sidebar, "admin-sidebar");
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->admin_sidebar),
                                  GTK_SELECTION_BROWSE);
  gtk_container_add(GTK_CONTAINER(sw), app->admin_sidebar);

  app->admin_stack = gtk_stack_new();
  gtk_stack_set_transition_type(GTK_STACK(app->admin_stack),
                                GTK_STACK_TRANSITION_TYPE_NONE);
  gtk_widget_set_hexpand(app->admin_stack, TRUE);
  gtk_widget_set_vexpand(app->admin_stack, TRUE);

  for (int i = 0; i < ADMIN_NAV_COUNT; i++) {
    const char *name = ADMIN_NAV_LABELS[i];
    gtk_stack_add_named(GTK_STACK(app->admin_stack), make_admin_page(app, name),
                        name);

    GtkWidget *row = gtk_list_box_row_new();
    gtk_widget_set_size_request(row, 168, 44);
    GtkWidget *lab = gtk_label_new(name);
    gtk_label_set_xalign(GTK_LABEL(lab), 0.0f);
    gtk_widget_set_margin_start(lab, 16);
    gtk_widget_set_margin_end(lab, 12);
    gtk_container_add(GTK_CONTAINER(row), lab);
    g_object_set_data(G_OBJECT(row), "page", (gpointer)name);
    gtk_container_add(GTK_CONTAINER(app->admin_sidebar), row);
  }

  g_signal_connect(app->admin_sidebar, "row-selected", G_CALLBACK(on_admin_nav),
                   app);
  gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack),
                                   ADMIN_NAV_LABELS[0]);
  GtkListBoxRow *first =
      gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->admin_sidebar), 0);
  if (first)
    gtk_list_box_select_row(GTK_LIST_BOX(app->admin_sidebar), first);

  gtk_box_pack_start(GTK_BOX(hbox), sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(hbox), app->admin_stack, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(app->admin), hbox, TRUE, TRUE, 0);
}
