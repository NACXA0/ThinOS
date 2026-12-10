#include "app.h"

#include <crypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

void thin_admin_fill(ThinApp *app) {
  GtkNotebook *nb = GTK_NOTEBOOK(app->admin_notebook);

  /* 连接 */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    char *url = g_strdup_printf("Ravada: %s",
                                app->ravada_url ? app->ravada_url : "");
    gtk_box_pack_start(GTK_BOX(box), gtk_label_new(url), FALSE, FALSE, 8);
    g_free(url);
    GtkWidget *bt = gtk_button_new_with_label("扫描并配对蓝牙");
    gtk_widget_set_size_request(bt, 200, 44);
    g_signal_connect(bt, "clicked", G_CALLBACK(on_bt_scan), app);
    gtk_box_pack_start(GTK_BOX(box), bt, FALSE, FALSE, 4);
    GtkWidget *inst = gtk_button_new_with_label("安装到磁盘 / U 盘");
    gtk_widget_set_size_request(inst, 200, 44);
    g_signal_connect(inst, "clicked", G_CALLBACK(on_install), app);
    gtk_box_pack_start(GTK_BOX(box), inst, FALSE, FALSE, 4);
    gtk_notebook_append_page(nb, box, gtk_label_new("连接"));
  }

  /* 网络诊断 */
  {
    char *info = run_capture(
        "echo '=== 地址 ==='; ip -br addr; echo; echo '=== 路由 ==='; ip "
        "route; echo; echo '=== 时间 ==='; timedatectl 2>/dev/null || date; "
        "echo; echo '=== 日志 ==='; journalctl -t thinos -n 30 --no-pager "
        "2>/dev/null | tail -30");
    gtk_notebook_append_page(nb, scrolled_text(info), gtk_label_new("网络诊断"));
    free(info);
  }

  /* 档位 */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(box), gtk_label_new("默认场景档位（下次会话生效）"),
                       FALSE, FALSE, 8);
    const char *names[] = {"office", "media", "poor"};
    const char *labels[] = {"办公", "媒体/电影", "恶劣链路"};
    for (int i = 0; i < 3; i++) {
      GtkWidget *btn = gtk_button_new_with_label(labels[i]);
      gtk_widget_set_size_request(btn, 200, 44);
      g_object_set_data(G_OBJECT(btn), "profile", (gpointer)names[i]);
      g_signal_connect(btn, "clicked", G_CALLBACK(on_profile), app);
      gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 4);
    }
    gtk_notebook_append_page(nb, box, gtk_label_new("档位"));
  }

  /* USB */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    char *usb = run_capture(
        "jq -r '.usb_allow // [] | .[] | \"\\(.vendor):\\(.product) "
        "\\(.comment // \"\")\"' /etc/thinos/config.merged.json 2>/dev/null");
    gtk_box_pack_start(GTK_BOX(box), scrolled_text(usb), TRUE, TRUE, 4);
    free(usb);
    GtkWidget *add = gtk_button_new_with_label("添加 USB 白名单项");
    gtk_widget_set_size_request(add, 200, 44);
    g_signal_connect(add, "clicked", G_CALLBACK(add_usb_row), app);
    gtk_box_pack_start(GTK_BOX(box), add, FALSE, FALSE, 4);
    gtk_notebook_append_page(nb, box, gtk_label_new("USB 名单"));
  }

  /* 电源策略 */
  {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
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
    gtk_notebook_append_page(nb, box, gtk_label_new("电源策略"));
  }

  /* 关于 */
  {
    char *ver = thin_read_file("/etc/thinos/version");
    char host[128] = {0};
    gethostname(host, sizeof(host) - 1);
    char *about = g_strdup_printf(
        "主机: %s\n%s\n界面来源: %s\nui_format: %d\n联系方式: %s\n内存可用: "
        "见 /proc/meminfo\n",
        host, ver ? ver : "unknown",
        app->ui_source ? app->ui_source : "builtin", app->ui_format_loaded,
        app->support_contact ? app->support_contact : "");
    gtk_notebook_append_page(nb, scrolled_text(about), gtk_label_new("关于"));
    g_free(about);
    free(ver);
  }
}
