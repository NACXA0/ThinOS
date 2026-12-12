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
  if (!pass || !*pass)
    return false;
  /* Reject libc error tokens before strcmp */
  if (app->admin_password_hash[0] == '*')
    return false;
  char *hash = crypt(pass, app->admin_password_hash);
  if (!hash || hash[0] == '*')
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

/* Privileged helpers: try direct, then sudo -n (thinos sudoers). */
static char *spawn_capture(char **argv, int *status_out) {
  gchar *out = NULL, *err = NULL;
  gint st = -1;
  g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, &out, &err, &st,
               NULL);
  int code = (WIFEXITED(st) ? WEXITSTATUS(st) : -1);
  /* Retry with sudo when helper path is ours and direct failed (EPERM/etc). */
  if (code != 0 && argv && argv[0] &&
      g_str_has_prefix(argv[0], "/usr/local/thinos/bin/")) {
    g_free(out);
    g_free(err);
    out = NULL;
    err = NULL;
    int n = 0;
    while (argv[n])
      n++;
    char **sargv = g_new0(char *, (gsize)n + 3);
    sargv[0] = "sudo";
    sargv[1] = "-n";
    for (int i = 0; i < n; i++)
      sargv[i + 2] = argv[i];
    g_spawn_sync(NULL, sargv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, &out, &err,
                 &st, NULL);
    g_free(sargv);
    code = (WIFEXITED(st) ? WEXITSTATUS(st) : -1);
  }
  if (status_out)
    *status_out = code;
  g_free(err);
  return out; /* caller g_free */
}

static void show_admin_err(GtkWidget *parent, const char *msg) {
  GtkWidget *d = gtk_message_dialog_new(
      GTK_WINDOW(gtk_widget_get_toplevel(parent)), GTK_DIALOG_MODAL,
      GTK_MESSAGE_WARNING, GTK_BUTTONS_OK, "%s", msg ? msg : "操作失败");
  gtk_dialog_run(GTK_DIALOG(d));
  gtk_widget_destroy(d);
}

static int spawn_status(char **argv) {
  int st = -1;
  char *out = spawn_capture(argv, &st);
  g_free(out);
  return st;
}

static void kv_copy(const char *text, const char *key, char *buf, size_t n) {
  if (buf && n)
    buf[0] = 0;
  if (!text || !key || !buf || n == 0)
    return;
  size_t klen = strlen(key);
  const char *p = text;
  while (*p) {
    const char *eol = strchr(p, '\n');
    size_t len = eol ? (size_t)(eol - p) : strlen(p);
    if (len > 0 && p[len - 1] == '\r')
      len--;
    if (len > klen && strncmp(p, key, klen) == 0 && p[klen] == '=') {
      size_t vlen = len - klen - 1;
      if (vlen >= n)
        vlen = n - 1;
      memcpy(buf, p + klen + 1, vlen);
      buf[vlen] = 0;
      g_strstrip(buf);
      return;
    }
    if (!eol)
      break;
    p = eol + 1;
  }
}

static gboolean apply_scale_debounced(gpointer widget) {
  GtkWidget *w = widget;
  g_object_set_data(G_OBJECT(w), "debounce", NULL);
  const char *kind = g_object_get_data(G_OBJECT(w), "scale-kind");
  if (!kind)
    return G_SOURCE_REMOVE;
  int pct = (int)gtk_range_get_value(GTK_RANGE(w));
  if (pct < 0)
    pct = 0;
  if (pct > 100)
    pct = 100;
  char num[8];
  snprintf(num, sizeof(num), "%d", pct);
  char *argv[6] = {0};
  if (strcmp(kind, "brightness") == 0) {
    argv[0] = "/usr/local/thinos/bin/thinos-display";
    argv[1] = "--set-brightness";
    argv[2] = num;
    argv[3] = NULL;
  } else if (strcmp(kind, "pointer") == 0) {
    argv[0] = "/usr/local/thinos/bin/thinos-locale";
    argv[1] = "--set-pointer-speed";
    argv[2] = num;
    argv[3] = NULL;
  } else if (strcmp(kind, "sink") == 0 || strcmp(kind, "source") == 0) {
    argv[0] = "/usr/local/thinos/bin/thinos-audio";
    argv[1] = "--set-volume";
    argv[2] = (char *)kind;
    argv[3] = num;
    argv[4] = NULL;
  } else
    return G_SOURCE_REMOVE;
  if (spawn_status(argv) != 0 && !g_object_get_data(G_OBJECT(w), "warned")) {
    g_object_set_data(G_OBJECT(w), "warned", GINT_TO_POINTER(1));
    show_admin_err(w, "设置未生效");
  }
  return G_SOURCE_REMOVE;
}

static void on_debounced_scale(GtkRange *r, gpointer data) {
  g_object_set_data(G_OBJECT(r), "scale-kind", data);
  gpointer old = g_object_get_data(G_OBJECT(r), "debounce");
  if (old)
    g_source_remove(GPOINTER_TO_UINT(old));
  guint id = g_timeout_add(200, apply_scale_debounced, r);
  g_object_set_data(G_OBJECT(r), "debounce", GUINT_TO_POINTER(id));
}

static void on_scale_destroy(GtkWidget *w, gpointer data) {
  (void)data;
  gpointer old = g_object_get_data(G_OBJECT(w), "debounce");
  if (old)
    g_source_remove(GPOINTER_TO_UINT(old));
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

static bool json_escape(const char *in, char *out, size_t n) {
  size_t j = 0;
  if (!in || !out || n == 0)
    return false;
  for (const unsigned char *p = (const unsigned char *)in; *p; p++) {
    if (*p == '"' || *p == '\\') {
      if (j + 2 >= n)
        return false;
      out[j++] = '\\';
      out[j++] = (char)*p;
      continue;
    }
    if (*p < 0x20)
      return false;
    if (j + 1 >= n)
      return false;
    out[j++] = (char)*p;
  }
  out[j] = 0;
  return true;
}

static bool url_host(const char *url, char *host, size_t n) {
  const char *p = strstr(url ? url : "", "://");
  if (!p || n < 2)
    return false;
  p += 3;
  size_t i = 0;
  while (p[i] && p[i] != '/' && p[i] != ':' && p[i] != '?' && p[i] != '#') {
    unsigned char c = (unsigned char)p[i];
    if (!(g_ascii_isalnum(c) || c == '.' || c == '-' || c == '_'))
      return false;
    if (i + 1 >= n)
      return false;
    host[i] = (char)c;
    i++;
  }
  host[i] = 0;
  return i > 0;
}

static bool probe_url(const char *url, char **detail) {
  char *argv[] = {"curl", "-sS", "-m", "3", "-o", "/dev/null", "-w",
                  "HTTP %{http_code}", (char *)url, NULL};
  gchar *out = NULL, *err = NULL;
  gint st = -1;
  GError *error = NULL;
  gboolean spawned =
      g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, &out, &err,
                   &st, &error);
  if (!spawned) {
    g_clear_error(&error);
    g_free(out);
    g_free(err);
    char host[256];
    if (!url_host(url, host, sizeof(host))) {
      *detail = g_strdup("无法解析主机");
      return false;
    }
    char *pargv[] = {"ping", "-c", "1", "-W", "3", host, NULL};
    gint pst = -1;
    spawned = g_spawn_sync(NULL, pargv, NULL,
                           G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL |
                               G_SPAWN_STDERR_TO_DEV_NULL,
                           NULL, NULL, NULL, NULL, &pst, NULL);
    bool ok = spawned && WIFEXITED(pst) && WEXITSTATUS(pst) == 0;
    *detail = g_strdup(ok ? "ping 通" : "ping 失败");
    return ok;
  }
  int code = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
  brief_probe_text(out);
  brief_probe_text(err);
  if (out && out[0])
    *detail = g_strdup(out);
  else if (err && err[0])
    *detail = g_strdup(err);
  else
    *detail = g_strdup(code == 0 ? "已响应" : "无响应");
  g_free(out);
  g_free(err);
  return code == 0;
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

static void on_bt_pair_ok(GtkButton *b, gpointer data) {
  (void)b;
  gtk_dialog_response(GTK_DIALOG(data), GTK_RESPONSE_OK);
}

static bool valid_bt_mac(const char *mac) {
  if (!mac || strlen(mac) != 17)
    return false;
  for (int i = 0; i < 17; i++) {
    if ((i + 1) % 3 == 0) {
      if (mac[i] != ':')
        return false;
    } else if (!g_ascii_isxdigit((guchar)mac[i]))
      return false;
  }
  return true;
}

typedef struct {
  ThinApp *app;
  GtkWidget *paired;
  GtkWidget *nearby;
  bool syncing;
  guint refresh_id;
} BtUi;

static void refresh_bt_lists(BtUi *ui);
static void fill_bt_nearby(BtUi *ui, const char *text);

static void on_bt_scan(GtkButton *b, gpointer data) {
  (void)b;
  BtUi *ui = data;
  ThinApp *app = ui->app;
  char *scan_argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", "--scan", NULL};
  int st = -1;
  char *out = spawn_capture(scan_argv, &st);
  GtkWidget *d = gtk_dialog_new_with_buttons(
      "蓝牙设备", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "关闭",
      GTK_RESPONSE_CLOSE, NULL);
  GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(d));
  GtkWidget *list = gtk_list_box_new();
  char *dup = g_strdup(out ? out : "");
  char *save = NULL;
  for (char *line = strtok_r(dup, "\n", &save); line;
       line = strtok_r(NULL, "\n", &save)) {
    GtkWidget *lab = gtk_label_new(line);
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_list_box_insert(GTK_LIST_BOX(list), lab, -1);
  }
  g_free(dup);
  gtk_box_pack_start(GTK_BOX(area), list, TRUE, TRUE, 8);
  GtkWidget *pair = gtk_button_new_with_label("配对选中");
  gtk_widget_set_size_request(pair, 160, 44);
  gtk_box_pack_start(GTK_BOX(area), pair, FALSE, FALSE, 8);
  g_signal_connect(pair, "clicked", G_CALLBACK(on_bt_pair_ok), d);
  gtk_widget_show_all(d);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  if (r == GTK_RESPONSE_OK) {
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(list));
    if (row) {
      GtkWidget *child = gtk_bin_get_child(GTK_BIN(row));
      const char *line = gtk_label_get_text(GTK_LABEL(child));
      char mac[32] = {0};
      sscanf(line, "%31[^|]", mac);
      if (valid_bt_mac(mac)) {
        char *argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", "--pair", mac,
                        NULL};
        if (spawn_status(argv) != 0)
          show_admin_err(app->window, "配对失败");
      }
    }
  }
  gtk_widget_destroy(d);
  fill_bt_nearby(ui, out);
  refresh_bt_lists(ui);
  g_free(out);
}

/* Merge a JSON object fragment into /var/lib/thinos/config.mac.json.
   Never calls thinos-fetch-config (that can truncate the overlay). */
static bool write_mac_overlay(const char *json_fragment) {
  if (!json_fragment || !*json_fragment)
    return false;
  g_mkdir_with_parents("/var/lib/thinos", 0755);
  g_mkdir_with_parents("/run/thinos", 0755);
  const char *path = "/var/lib/thinos/config.mac.json";
  char tmp_frag[64];
  snprintf(tmp_frag, sizeof(tmp_frag), "/run/thinos/overlay-%d.json", getpid());
  FILE *f = fopen(tmp_frag, "w");
  if (!f)
    return false;
  if (fputs(json_fragment, f) < 0) {
    fclose(f);
    unlink(tmp_frag);
    return false;
  }
  fclose(f);

  char *existing = thin_read_file(path);
  bool ok = false;
  if (existing && *existing) {
    char out_tmp[96];
    snprintf(out_tmp, sizeof(out_tmp), "%s.tmp", path);
    char *argv[] = {"jq", "-s", ".[0] * .[1]", (char *)path, tmp_frag, NULL};
    gchar *sout = NULL;
    gint status = 0;
    GError *err = NULL;
    if (g_spawn_sync(NULL, argv, NULL,
                     G_SPAWN_SEARCH_PATH | G_SPAWN_STDERR_TO_DEV_NULL, NULL,
                     NULL, &sout, NULL, &status, &err) &&
        WIFEXITED(status) && WEXITSTATUS(status) == 0 && sout) {
      FILE *o = fopen(out_tmp, "w");
      if (o) {
        fputs(sout, o);
        fflush(o);
        fsync(fileno(o));
        fclose(o);
        if (rename(out_tmp, path) == 0)
          ok = true;
        else
          unlink(out_tmp);
      }
    }
    if (err)
      g_error_free(err);
    g_free(sout);
  } else {
    if (rename(tmp_frag, path) == 0) {
      ok = true;
      tmp_frag[0] = 0; /* already moved */
    } else {
      FILE *o = fopen(path, "w");
      if (o) {
        fputs(json_fragment, o);
        fflush(o);
        fsync(fileno(o));
        fclose(o);
        ok = true;
      }
    }
  }
  free(existing);
  if (tmp_frag[0])
    unlink(tmp_frag);
  if (ok)
    g_spawn_command_line_async(
        "bash -c 'source /usr/local/thinos/lib/config.sh; merge_configs' "
        ">/dev/null 2>&1",
        NULL);
  return ok;
}

static bool known_profile(const char *prof) {
  return prof && (strcmp(prof, "office") == 0 || strcmp(prof, "media") == 0 ||
                  strcmp(prof, "poor") == 0 || strcmp(prof, "design") == 0);
}

static void on_profile(ThinApp *app, const char *prof) {
  if (!app || !known_profile(prof))
    return;
  char frag[128];
  snprintf(frag, sizeof(frag), "{\"default_profile\":\"%s\"}", prof);
  if (!write_mac_overlay(frag))
    return;
  FILE *f = fopen("/var/lib/thinos/active-profile", "w");
  if (f) {
    fwrite(prof, 1, strlen(prof), f);
    fputc('\n', f);
    fclose(f);
  }
  thin_banner_persist_hint(app->window);
  free(app->default_profile);
  app->default_profile = g_strdup(prof);
}

static void on_profile_radio(GtkToggleButton *b, gpointer data) {
  if (!gtk_toggle_button_get_active(b))
    return;
  const char *prof = g_object_get_data(G_OBJECT(b), "profile");
  on_profile(data, prof);
}

static void on_power_policy(GtkToggleButton *b, gpointer data) {
  ThinApp *app = data;
  const char *key = g_object_get_data(G_OBJECT(b), "key");
  if (!key || (strcmp(key, "allow_shutdown") != 0 &&
               strcmp(key, "allow_reboot") != 0))
    return;
  gboolean on = gtk_toggle_button_get_active(b);
  char frag[128];
  snprintf(frag, sizeof(frag), "{\"%s\":%s}", key, on ? "true" : "false");
  if (!write_mac_overlay(frag))
    return;
  if (strcmp(key, "allow_shutdown") == 0)
    app->allow_shutdown = on;
  if (strcmp(key, "allow_reboot") == 0)
    app->allow_reboot = on;
  thin_apply_power_visibility(app);
  thin_banner_persist_hint(app->window);
}

static void on_idle_minutes(GtkComboBox *c, gpointer data) {
  ThinApp *app = data;
  int idx = gtk_combo_box_get_active(c);
  static const int map[] = {1, 5, 15, 0};
  if (idx < 0 || idx > 3)
    return;
  int minutes = map[idx];
  app->idle_minutes = minutes;
  char frag[64];
  snprintf(frag, sizeof(frag), "{\"idle_minutes\":%d}", minutes);
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
}

static void on_suspend_minutes(GtkComboBox *c, gpointer data) {
  ThinApp *app = data;
  int idx = gtk_combo_box_get_active(c);
  static const int map[] = {0, 10, 30};
  if (idx < 0 || idx > 2)
    return;
  int n = map[idx];
  char frag[64];
  snprintf(frag, sizeof(frag), "{\"idle_suspend_minutes\":%d}", n);
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  char num[16];
  snprintf(num, sizeof(num), "%d", n);
  char *argv[] = {"/usr/local/thinos/bin/thinos-power", "--suspend-minutes", num,
                  NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "挂起策略未生效");
}

static void on_lid_lock(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  ThinApp *app = data;
  gboolean on = gtk_switch_get_active(GTK_SWITCH(obj));
  char frag[48];
  snprintf(frag, sizeof(frag), "{\"lid_lock\":%s}", on ? "true" : "false");
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  char *argv[] = {"/usr/local/thinos/bin/thinos-power", "--lid-lock",
                  on ? "on" : "off", NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(obj), "合盖策略未生效");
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
  thin_entry_filter_disk(GTK_ENTRY(entry));
  gtk_widget_set_size_request(entry, 200, 44);
  gtk_box_pack_start(GTK_BOX(area), entry, FALSE, FALSE, 4);
  GtkWidget *confirm = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(confirm), "输入容量 GB 整数确认");
  thin_entry_filter_digits(GTK_ENTRY(confirm), 6);
  gtk_widget_set_size_request(confirm, 200, 44);
  gtk_box_pack_start(GTK_BOX(area), confirm, FALSE, FALSE, 4);
  gtk_widget_show_all(d);
  int r = gtk_dialog_run(GTK_DIALOG(d));
  if (r == GTK_RESPONSE_OK) {
    const char *disk = gtk_entry_get_text(GTK_ENTRY(entry));
    const char *gb = gtk_entry_get_text(GTK_ENTRY(confirm));
    const char *err = NULL;
    if (!thin_valid_disk_name(disk))
      err = "盘名无效（仅字母数字，如 sda / nvme0n1）";
    else if (!gb || !*gb || atoi(gb) <= 0)
      err = "请输入正整数容量（GB）确认";
    if (err) {
      GtkWidget *msg = gtk_message_dialog_new(
          GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING,
          GTK_BUTTONS_OK, "%s", err);
      gtk_dialog_run(GTK_DIALOG(msg));
      gtk_widget_destroy(msg);
    } else {
      char *argv[] = {"sudo",
                      "-n",
                      "/usr/local/thinos/bin/thinos-install",
                      "--apply",
                      (char *)disk,
                      (char *)gb,
                      NULL};
      gint status = 0;
      gboolean spawned =
          g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                       NULL, &status, NULL);
      bool ok = spawned && WIFEXITED(status) && WEXITSTATUS(status) == 0;
      GtkWidget *msg = gtk_message_dialog_new(
          GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
          GTK_BUTTONS_OK, "%s",
          ok ? "安装完成" : "安装失败（检查目标盘与 sudoers）");
      gtk_dialog_run(GTK_DIALOG(msg));
      gtk_widget_destroy(msg);
    }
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
  gtk_entry_set_placeholder_text(GTK_ENTRY(v), "vendor 十六进制，如 0x0781");
  gtk_entry_set_placeholder_text(GTK_ENTRY(p), "product 十六进制，如 5581");
  thin_entry_filter_hex(GTK_ENTRY(v), 6);
  thin_entry_filter_hex(GTK_ENTRY(p), 6);
  gtk_box_pack_start(GTK_BOX(area), v, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(area), p, FALSE, FALSE, 4);
  gtk_widget_show_all(d);
  if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK) {
    const char *vv = gtk_entry_get_text(GTK_ENTRY(v));
    const char *pp = gtk_entry_get_text(GTK_ENTRY(p));
    if (!thin_valid_hex4(vv) || !thin_valid_hex4(pp)) {
      GtkWidget *msg = gtk_message_dialog_new(
          GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING,
          GTK_BUTTONS_OK, "%s", "Vendor / Product 须为 1–4 位十六进制");
      gtk_dialog_run(GTK_DIALOG(msg));
      gtk_widget_destroy(msg);
      gtk_widget_destroy(d);
      return;
    }
    g_mkdir_with_parents("/var/lib/thinos", 0755);
    g_mkdir_with_parents("/run/thinos", 0755);
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "/run/thinos/usb-%d.json", getpid());
    FILE *f = fopen(tmp, "w");
    if (f) {
      fprintf(f, "{\"usb_allow\":[{\"vendor\":\"%s\",\"product\":\"%s\"}]}", vv,
              pp);
      fclose(f);
      const char *path = "/var/lib/thinos/config.mac.json";
      char out_tmp[96];
      snprintf(out_tmp, sizeof(out_tmp), "%s.tmp", path);
      /* Seed empty object if overlay missing — never fall back to overwriting
         the whole file with only usb_allow. */
      if (access(path, R_OK) != 0) {
        FILE *seed = fopen(path, "w");
        if (seed) {
          fputs("{}", seed);
          fclose(seed);
        }
      }
      char *argv[] = {
          "jq", "-s",
          ".[0] as $a | .[1] as $b | $a * $b | .usb_allow = "
          "(($a.usb_allow // []) + ($b.usb_allow // []))",
          (char *)path, tmp, NULL};
      gchar *sout = NULL;
      gint status = 0;
      if (g_spawn_sync(NULL, argv, NULL,
                       G_SPAWN_SEARCH_PATH | G_SPAWN_STDERR_TO_DEV_NULL, NULL,
                       NULL, &sout, NULL, &status, NULL) &&
          WIFEXITED(status) && WEXITSTATUS(status) == 0 && sout) {
        FILE *o = fopen(out_tmp, "w");
        if (o) {
          fputs(sout, o);
          fflush(o);
          fsync(fileno(o));
          fclose(o);
          if (rename(out_tmp, path) == 0) {
            g_spawn_command_line_async(
                "bash -c 'source /usr/local/thinos/lib/config.sh; "
                "merge_configs' >/dev/null 2>&1",
                NULL);
            thin_banner_persist_hint(app->window);
          } else {
            unlink(out_tmp);
          }
        }
      }
      g_free(sout);
      unlink(tmp);
    }
  }
  gtk_widget_destroy(d);
}

static void on_test_connect(GtkButton *b, gpointer data) {
  ThinApp *app = data;
  GtkWidget *status = g_object_get_data(G_OBJECT(b), "status");
  GtkWidget *url_e = g_object_get_data(G_OBJECT(b), "url-entry");
  const char *url = NULL;
  if (url_e)
    url = gtk_entry_get_text(GTK_ENTRY(url_e));
  if (!url || !*url)
    url = (app->ravada_url && app->ravada_url[0]) ? app->ravada_url : NULL;
  if (!status)
    return;
  if (!url || !*url) {
    gtk_label_set_text(GTK_LABEL(status), "测试失败 · 请填写服务器地址");
    gtk_widget_set_name(status, "connect-fail");
    return;
  }
  if (!thin_valid_url(url)) {
    gtk_label_set_text(GTK_LABEL(status),
                       "格式无效 · 须以 http:// 或 https:// 开头");
    gtk_widget_set_name(status, "connect-fail");
    return;
  }
  if (url_e) {
    g_free(app->ravada_url);
    app->ravada_url = g_strdup(url);
  }
  gtk_label_set_text(GTK_LABEL(status), "正在测试…");
  gtk_widget_set_name(status, "connect-status");
  while (gtk_events_pending())
    gtk_main_iteration();

  char *detail = NULL;
  bool ok = probe_url(url, &detail);
  const char *text = (detail && detail[0]) ? detail : (ok ? "已响应" : "无响应");
  char *msg = g_strdup_printf("%s · %s", ok ? "测试成功" : "测试失败", text);
  gtk_label_set_text(GTK_LABEL(status), msg);
  gtk_widget_set_name(status, ok ? "connect-ok" : "connect-fail");
  g_free(msg);
  g_free(detail);
  if (!ok)
    return;
  char esc[600];
  if (!json_escape(url, esc, sizeof(esc))) {
    show_admin_err(GTK_WIDGET(b), "服务器地址无法保存");
    return;
  }
  char frag[700];
  int nw = snprintf(frag, sizeof(frag), "{\"ravada_url\":\"%s\"}", esc);
  if (nw < 0 || (size_t)nw >= sizeof(frag)) {
    show_admin_err(GTK_WIDGET(b), "服务器地址无法保存");
    return;
  }
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  else
    show_admin_err(GTK_WIDGET(b), "服务器地址保存失败");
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
  if (r != GTK_RESPONSE_ACCEPT)
    return;
  const char *mac = g_object_get_data(G_OBJECT(b), "mac");
  if (!valid_bt_mac(mac)) {
    show_admin_err(GTK_WIDGET(b), "设备地址无效");
    return;
  }
  char *argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", "--remove",
                  (char *)mac, NULL};
  if (spawn_status(argv) != 0) {
    show_admin_err(GTK_WIDGET(b), "移除失败");
    return;
  }
  if (row)
    g_idle_add(destroy_later, row);
}

static GtkWidget *page_frame(void) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
  gtk_container_set_border_width(GTK_CONTAINER(box), 16);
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


static GtkWidget *field_label(const char *text) {
  GtkWidget *l = gtk_label_new(text);
  gtk_widget_set_name(l, "form-label");
  gtk_widget_set_halign(l, GTK_ALIGN_START);
  return l;
}

static GtkWidget *page_heading(const char *icon, const char *title) {
  GtkWidget *h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_set_margin_bottom(h, 4);
  if (icon)
    gtk_box_pack_start(
        GTK_BOX(h),
        gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON), FALSE, FALSE,
        0);
  GtkWidget *ht = gtk_label_new(title);
  gtk_widget_set_name(ht, "title");
  gtk_widget_set_halign(ht, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(h), ht, FALSE, FALSE, 0);
  return h;
}

static void commit_hostname(GtkWidget *entry, ThinApp *app) {
  const char *name = gtk_entry_get_text(GTK_ENTRY(entry));
  const char *done = g_object_get_data(G_OBJECT(entry), "applied");
  if (!name || (done && strcmp(done, name) == 0))
    return;
  if (!thin_valid_hostname(name)) {
    show_admin_err(entry, "主机名仅允许字母、数字、. 与 -");
    return;
  }
  char *argv[] = {"/usr/local/thinos/bin/thinos-set-hostname", (char *)name,
                  NULL};
  if (spawn_status(argv) == 0) {
    g_object_set_data_full(G_OBJECT(entry), "applied", g_strdup(name), g_free);
    thin_banner_persist_hint(app->window);
  } else
    show_admin_err(entry, "设置主机名失败");
}

static gboolean on_hostname_focus(GtkWidget *w, GdkEvent *e, gpointer data) {
  (void)e;
  commit_hostname(w, data);
  return FALSE;
}

static void on_hostname_activate(GtkEntry *e, gpointer data) {
  commit_hostname(GTK_WIDGET(e), data);
}

static GtkWidget *page_connect(ThinApp *app) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(
      GTK_BOX(box), page_heading("network-server-symbolic", "服务器连接"), FALSE,
      FALSE, 0);

  GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_name(card, "admin-form-card");
  gtk_container_set_border_width(GTK_CONTAINER(card), 16);

  gtk_box_pack_start(GTK_BOX(card), field_label("服务器地址"), FALSE, FALSE, 0);
  GtkWidget *url = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(url), "https://broker.example:443");
  gtk_entry_set_input_purpose(GTK_ENTRY(url), GTK_INPUT_PURPOSE_URL);
  gtk_entry_set_max_length(GTK_ENTRY(url), 256);
  gtk_entry_set_text(GTK_ENTRY(url),
                     app->ravada_url && *app->ravada_url
                         ? app->ravada_url
                         : "https://broker.example:443");
  gtk_widget_set_hexpand(url, TRUE);
  gtk_box_pack_start(GTK_BOX(card), url, FALSE, FALSE, 0);

  gtk_box_pack_start(GTK_BOX(card), field_label("协议"), FALSE, FALSE, 0);
  GtkWidget *proto = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(proto), "SPICE · TLS");
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(proto), "SPICE");
  gtk_combo_box_set_active(GTK_COMBO_BOX(proto), 0);
  gtk_box_pack_start(GTK_BOX(card), proto, FALSE, FALSE, 0);

  gtk_box_pack_start(GTK_BOX(card), field_label("本机标识"), FALSE, FALSE, 0);
  GtkWidget *host = gtk_entry_new();
  char hn[128] = {0};
  gethostname(hn, sizeof(hn) - 1);
  gtk_entry_set_max_length(GTK_ENTRY(host), 63);
  const char *hn_show = hn[0] ? hn : "ThinOS-Lab-01";
  gtk_entry_set_text(GTK_ENTRY(host), hn_show);
  g_object_set_data_full(G_OBJECT(host), "applied", g_strdup(hn_show), g_free);
  g_signal_connect(host, "focus-out-event", G_CALLBACK(on_hostname_focus), app);
  g_signal_connect(host, "activate", G_CALLBACK(on_hostname_activate), app);
  gtk_box_pack_start(GTK_BOX(card), host, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), card, FALSE, FALSE, 0);

  GtkWidget *test = gtk_button_new_with_label("测试连接");
  gtk_widget_set_hexpand(test, TRUE);
  gtk_widget_set_size_request(test, -1, 48);
  gtk_style_context_add_class(gtk_widget_get_style_context(test),
                              "suggested-action");
  GtkWidget *status = gtk_label_new("未测试");
  gtk_widget_set_name(status, "connect-status");
  gtk_label_set_xalign(GTK_LABEL(status), 0.0f);
  gtk_widget_set_hexpand(status, TRUE);
  g_object_set_data(G_OBJECT(test), "status", status);
  g_object_set_data(G_OBJECT(test), "url-entry", url);
  g_signal_connect(test, "clicked", G_CALLBACK(on_test_connect), app);
  gtk_box_pack_start(GTK_BOX(box), test, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), status, FALSE, FALSE, 0);

  GtkWidget *inst = gtk_button_new_with_label("安装到磁盘 / U 盘");
  gtk_widget_set_size_request(inst, -1, 44);
  g_signal_connect(inst, "clicked", G_CALLBACK(on_install), app);
  gtk_box_pack_end(GTK_BOX(box), inst, FALSE, FALSE, 0);
  return box;
}

typedef struct {
  ThinApp *app;
  GtkWidget *mode;
  GtkWidget *ip;
  GtkWidget *mask;
  GtkWidget *gw;
  GtkWidget *dns;
  GtkWidget *diag;
  GtkWidget *wired;
  GtkWidget *wifi;
  bool syncing;
  guint apply_src;
} NetUi;

static bool net_is_dhcp(NetUi *ui) {
  return gtk_combo_box_get_active(GTK_COMBO_BOX(ui->mode)) != 1;
}

static void net_apply_diag(NetUi *ui, const char *text) {
  char iface[32], up[8], method[16], addr[40], wifip[8], ssid[64];
  kv_copy(text, "wired_iface", iface, sizeof(iface));
  kv_copy(text, "wired_up", up, sizeof(up));
  kv_copy(text, "method", method, sizeof(method));
  kv_copy(text, "address", addr, sizeof(addr));
  kv_copy(text, "wifi_powered", wifip, sizeof(wifip));
  kv_copy(text, "wifi_ssid", ssid, sizeof(ssid));
  char buf[256];
  snprintf(buf, sizeof(buf), "%s %s · %s · %s · Wi-Fi %s%s%s",
           iface[0] ? iface : "有线", strcmp(up, "1") == 0 ? "已连接" : "未连接",
           method[0] ? method : "—", addr[0] ? addr : "无地址",
           strcmp(wifip, "1") == 0 ? "开" : "关", ssid[0] ? " · " : "", ssid);
  gtk_label_set_text(GTK_LABEL(ui->diag), buf);
}

static void net_fill(NetUi *ui, const char *text, bool entries) {
  ui->syncing = true;
  if (text) {
    char method[16], addr[40], mask[40], gw[40], dns[64], up[8], wifip[8];
    kv_copy(text, "method", method, sizeof(method));
    kv_copy(text, "address", addr, sizeof(addr));
    kv_copy(text, "netmask", mask, sizeof(mask));
    kv_copy(text, "gateway", gw, sizeof(gw));
    kv_copy(text, "dns", dns, sizeof(dns));
    kv_copy(text, "wired_up", up, sizeof(up));
    kv_copy(text, "wifi_powered", wifip, sizeof(wifip));
    char *comma = strchr(dns, ',');
    if (comma)
      *comma = 0;
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui->mode),
                            strcmp(method, "static") == 0 ? 1 : 0);
    if (entries) {
      gtk_entry_set_text(GTK_ENTRY(ui->ip), thin_valid_ipv4(addr) ? addr : "");
      gtk_entry_set_text(GTK_ENTRY(ui->mask), thin_valid_ipv4(mask) ? mask : "");
      gtk_entry_set_text(GTK_ENTRY(ui->gw), thin_valid_ipv4(gw) ? gw : "");
      gtk_entry_set_text(GTK_ENTRY(ui->dns), thin_valid_ipv4(dns) ? dns : "");
    }
    gtk_switch_set_active(GTK_SWITCH(ui->wired), strcmp(up, "1") == 0);
    gtk_switch_set_active(GTK_SWITCH(ui->wifi), strcmp(wifip, "1") == 0);
    net_apply_diag(ui, text);
  } else
    gtk_label_set_text(GTK_LABEL(ui->diag), "无法读取网络状态");
  ui->syncing = false;
}

static bool apply_net(NetUi *ui, bool complain) {
  if (!ui || ui->syncing)
    return false;
  if (net_is_dhcp(ui)) {
    char *argv[] = {"/usr/local/thinos/bin/thinos-net", "--method", "dhcp", NULL};
    if (spawn_status(argv) != 0) {
      if (complain)
        show_admin_err(ui->app->window, "切换 DHCP 失败");
      return false;
    }
    return true;
  }
  const char *addr = gtk_entry_get_text(GTK_ENTRY(ui->ip));
  const char *mask = gtk_entry_get_text(GTK_ENTRY(ui->mask));
  const char *gw = gtk_entry_get_text(GTK_ENTRY(ui->gw));
  const char *dns = gtk_entry_get_text(GTK_ENTRY(ui->dns));
  if (!thin_valid_ipv4(addr) || !thin_valid_ipv4(mask) || !thin_valid_ipv4(gw) ||
      !thin_valid_ipv4(dns)) {
    if (complain)
      show_admin_err(ui->app->window, "静态地址需要有效的 IPv4");
    return false;
  }
  char *argv[] = {"/usr/local/thinos/bin/thinos-net", "--static", "--address",
                  (char *)addr, "--netmask", (char *)mask, "--gateway",
                  (char *)gw, "--dns", (char *)dns, NULL};
  if (spawn_status(argv) != 0) {
    if (complain)
      show_admin_err(ui->app->window, "设置静态地址失败");
    return false;
  }
  return true;
}

static void net_refresh_diag(NetUi *ui) {
  char *argv[] = {"/usr/local/thinos/bin/thinos-net", "--status", NULL};
  int st = -1;
  char *text = spawn_capture(argv, &st);
  if (st == 0 && text)
    net_apply_diag(ui, text);
  else if (ui->diag)
    gtk_label_set_text(GTK_LABEL(ui->diag), "无法读取网络状态");
  g_free(text);
}

static gboolean net_apply_idle(gpointer data) {
  NetUi *ui = data;
  ui->apply_src = 0;
  if (!ui->syncing && apply_net(ui, FALSE))
    net_refresh_diag(ui);
  return G_SOURCE_REMOVE;
}

static void net_schedule_apply(NetUi *ui) {
  if (!ui || ui->syncing)
    return;
  if (ui->apply_src)
    g_source_remove(ui->apply_src);
  ui->apply_src = g_timeout_add(400, net_apply_idle, ui);
}

static void on_net_mode(GtkComboBox *c, gpointer data) {
  (void)c;
  NetUi *ui = data;
  if (ui->syncing)
    return;
  if (apply_net(ui, TRUE))
    net_refresh_diag(ui);
}

static void on_net_entry(GtkEditable *e, gpointer data) {
  (void)e;
  NetUi *ui = data;
  if (ui->syncing || net_is_dhcp(ui))
    return;
  net_schedule_apply(ui);
}

static gboolean on_net_focus(GtkWidget *w, GdkEvent *e, gpointer data) {
  (void)w;
  (void)e;
  NetUi *ui = data;
  if (ui->syncing || net_is_dhcp(ui))
    return FALSE;
  if (ui->apply_src) {
    g_source_remove(ui->apply_src);
    ui->apply_src = 0;
  }
  if (apply_net(ui, TRUE))
    net_refresh_diag(ui);
  return FALSE;
}

static void on_net_activate(GtkEntry *e, gpointer data) {
  on_net_focus(GTK_WIDGET(e), NULL, data);
}

static void on_net_link(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  NetUi *ui = data;
  if (ui->syncing)
    return;
  gboolean on = gtk_switch_get_active(GTK_SWITCH(obj));
  const char *flag = (obj == G_OBJECT(ui->wifi)) ? "--wifi" : "--wired";
  char *argv[] = {"/usr/local/thinos/bin/thinos-net", (char *)flag,
                  on ? "on" : "off", NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(obj), "设置网络开关失败");
  else
    net_refresh_diag(ui);
}

static void on_net_destroy(GtkWidget *w, gpointer data) {
  (void)w;
  NetUi *ui = data;
  ui->syncing = true;
  if (ui->apply_src) {
    g_source_remove(ui->apply_src);
    ui->apply_src = 0;
  }
}

static void on_net_redetect(GtkButton *b, gpointer data) {
  (void)b;
  NetUi *ui = data;
  apply_net(ui, TRUE);
  char *argv[] = {"/usr/local/thinos/bin/thinos-net", "--status", NULL};
  int st = -1;
  char *text = spawn_capture(argv, &st);
  if (st == 0)
    net_fill(ui, text, TRUE);
  else
    gtk_label_set_text(GTK_LABEL(ui->diag), "无法读取网络状态");
  g_free(text);
}

static GtkWidget *page_network(ThinApp *app) {
  NetUi *ui = g_new0(NetUi, 1);
  ui->app = app;
  GtkWidget *box = page_frame();
  g_object_set_data_full(G_OBJECT(box), "net-ui", ui, g_free);
  g_signal_connect(box, "destroy", G_CALLBACK(on_net_destroy), ui);
  gtk_box_pack_start(GTK_BOX(box),
                     page_heading("network-wired-symbolic", "网络"), FALSE,
                     FALSE, 0);

  GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_name(card, "admin-form-card");
  gtk_container_set_border_width(GTK_CONTAINER(card), 16);

  GtkWidget *wrow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(wrow), field_label("有线网络"), TRUE, TRUE, 0);
  ui->wired = gtk_switch_new();
  gtk_box_pack_end(GTK_BOX(wrow), ui->wired, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), wrow, FALSE, FALSE, 0);

  ui->mode = gtk_combo_box_text_new();
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->mode), "DHCP");
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->mode), "静态");
  gtk_combo_box_set_active(GTK_COMBO_BOX(ui->mode), 0);
  gtk_box_pack_start(GTK_BOX(card), field_label("地址分配"), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), ui->mode, FALSE, FALSE, 0);

  const char *labs[] = {"IP 地址", "子网掩码", "网关", "DNS"};
  GtkWidget **slots[] = {&ui->ip, &ui->mask, &ui->gw, &ui->dns};
  for (int i = 0; i < 4; i++) {
    gtk_box_pack_start(GTK_BOX(card), field_label(labs[i]), FALSE, FALSE, 0);
    GtkWidget *e = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e), "x.x.x.x");
    thin_entry_filter_ipv4(GTK_ENTRY(e));
    *slots[i] = e;
    gtk_box_pack_start(GTK_BOX(card), e, FALSE, FALSE, 0);
  }

  GtkWidget *wifi_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(wifi_row), gtk_label_new("Wi-Fi"), TRUE, TRUE, 0);
  ui->wifi = gtk_switch_new();
  gtk_box_pack_end(GTK_BOX(wifi_row), ui->wifi, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), wifi_row, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), card, FALSE, FALSE, 0);

  gtk_box_pack_start(GTK_BOX(box), field_label("诊断"), FALSE, FALSE, 4);
  GtkWidget *dcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_widget_set_name(dcard, "admin-form-card");
  gtk_container_set_border_width(GTK_CONTAINER(dcard), 16);
  ui->diag = gtk_label_new("正在读取网络状态…");
  gtk_widget_set_halign(ui->diag, GTK_ALIGN_START);
  gtk_label_set_xalign(GTK_LABEL(ui->diag), 0.0f);
  gtk_box_pack_start(GTK_BOX(dcard), ui->diag, FALSE, FALSE, 0);
  GtkWidget *re = gtk_button_new_with_label("重新检测");
  gtk_widget_set_size_request(re, -1, 44);
  gtk_style_context_add_class(gtk_widget_get_style_context(re),
                              "suggested-action");
  g_signal_connect(re, "clicked", G_CALLBACK(on_net_redetect), ui);
  gtk_box_pack_start(GTK_BOX(dcard), re, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), dcard, FALSE, FALSE, 0);

  char *argv[] = {"/usr/local/thinos/bin/thinos-net", "--status", NULL};
  int st = -1;
  char *text = spawn_capture(argv, &st);
  if (st == 0)
    net_fill(ui, text, TRUE);
  else
    gtk_label_set_text(GTK_LABEL(ui->diag), "无法读取网络状态");
  g_free(text);

  g_signal_connect(ui->mode, "changed", G_CALLBACK(on_net_mode), ui);
  g_signal_connect(ui->wired, "notify::active", G_CALLBACK(on_net_link), ui);
  g_signal_connect(ui->wifi, "notify::active", G_CALLBACK(on_net_link), ui);
  GtkWidget *entries[] = {ui->ip, ui->mask, ui->gw, ui->dns};
  for (int i = 0; i < 4; i++) {
    g_signal_connect(entries[i], "changed", G_CALLBACK(on_net_entry), ui);
    g_signal_connect(entries[i], "focus-out-event", G_CALLBACK(on_net_focus), ui);
    g_signal_connect(entries[i], "activate", G_CALLBACK(on_net_activate), ui);
  }
  return box;
}

static GtkWidget *usb_dev_row(const char *name, const char *sub) {
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_size_request(row, -1, 52);
  gtk_box_pack_start(
      GTK_BOX(row),
      gtk_image_new_from_icon_name("drive-removable-media-symbolic",
                                   GTK_ICON_SIZE_BUTTON),
      FALSE, FALSE, 0);
  GtkWidget *text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  GtkWidget *n = gtk_label_new(name && *name ? name : "USB 设备");
  GtkWidget *s = gtk_label_new(sub ? sub : "");
  gtk_widget_set_halign(n, GTK_ALIGN_START);
  gtk_widget_set_halign(s, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(text), n, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(text), s, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), text, TRUE, TRUE, 0);
  return row;
}

static void on_usb_policy(GtkToggleButton *b, gpointer data) {
  if (!gtk_toggle_button_get_active(b))
    return;
  ThinApp *app = data;
  const char *pol = g_object_get_data(G_OBJECT(b), "policy");
  if (!pol || (strcmp(pol, "local") != 0 && strcmp(pol, "redirect") != 0 &&
               strcmp(pol, "deny") != 0))
    return;
  char frag[64];
  snprintf(frag, sizeof(frag), "{\"usb_default_policy\":\"%s\"}", pol);
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
}

static void add_lsusb_rows(GtkWidget *box) {
  char *argv[] = {"lsusb", NULL};
  int st = -1;
  char *out = spawn_capture(argv, &st);
  bool any = false;
  if (out) {
    char *save = NULL;
    for (char *line = strtok_r(out, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
      int bus = 0, dev = 0;
      char id[16] = {0};
      char name[160] = {0};
      if (sscanf(line, "Bus %d Device %d: ID %15s %159[^\n]", &bus, &dev, id,
                 name) < 3)
        continue;
      char sub[80];
      snprintf(sub, sizeof(sub), "Bus %03d Device %03d · %s", bus, dev, id);
      gtk_box_pack_start(GTK_BOX(box), usb_dev_row(name[0] ? name : id, sub),
                         FALSE, FALSE, 2);
      any = true;
    }
  }
  g_free(out);
  if (!any) {
    GtkWidget *lab = gtk_label_new("未检测到 USB 设备");
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), lab, FALSE, FALSE, 2);
  }
}

static GtkWidget *page_usb(ThinApp *app) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(
      GTK_BOX(box), page_heading("drive-removable-media-symbolic", "USB"), FALSE,
      FALSE, 0);
  GtkWidget *policy = gtk_label_new("策略：本机 / 重定向 / 禁止");
  gtk_widget_set_halign(policy, GTK_ALIGN_END);
  gtk_box_pack_start(GTK_BOX(box), policy, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), field_label("已连接"), FALSE, FALSE, 4);
  add_lsusb_rows(box);

  gtk_box_pack_start(GTK_BOX(box), field_label("新设备默认"), FALSE, FALSE, 12);
  GtkWidget *choice = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  const char *labs[] = {"本机", "重定向", "禁止"};
  const char *pols[] = {"local", "redirect", "deny"};
  GtkWidget *group = NULL;
  GtkWidget *radios[3] = {0};
  for (int i = 0; i < 3; i++) {
    GtkWidget *r =
        group ? gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(group),
                                                           labs[i])
              : gtk_radio_button_new_with_label(NULL, labs[i]);
    group = r;
    radios[i] = r;
    g_object_set_data(G_OBJECT(r), "policy", (gpointer)pols[i]);
    gtk_box_pack_start(GTK_BOX(choice), r, FALSE, FALSE, 0);
  }
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radios[1]), TRUE);
  for (int i = 0; i < 3; i++)
    g_signal_connect(radios[i], "toggled", G_CALLBACK(on_usb_policy), app);
  gtk_box_pack_start(GTK_BOX(box), choice, FALSE, FALSE, 4);

  GtkWidget *add = gtk_button_new_with_label("添加 USB 白名单项");
  gtk_widget_set_size_request(add, -1, 44);
  g_signal_connect(add, "clicked", G_CALLBACK(add_usb_row), app);
  gtk_box_pack_end(GTK_BOX(box), add, FALSE, FALSE, 8);
  return box;
}

static void clear_box(GtkWidget *box) {
  GList *ch = gtk_container_get_children(GTK_CONTAINER(box));
  for (GList *l = ch; l; l = l->next)
    gtk_widget_destroy(GTK_WIDGET(l->data));
  g_list_free(ch);
}

static gboolean bt_refresh_idle(gpointer data);

static void bt_schedule_refresh(BtUi *ui) {
  if (ui && !ui->syncing && !ui->refresh_id)
    ui->refresh_id = g_idle_add(bt_refresh_idle, ui);
}

static void on_bt_cmd(GtkButton *b, gpointer data) {
  BtUi *ui = data;
  const char *mac = g_object_get_data(G_OBJECT(b), "mac");
  const char *op = g_object_get_data(G_OBJECT(b), "op");
  if (!valid_bt_mac(mac) || !op)
    return;
  char *argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", (char *)op,
                  (char *)mac, NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(b), "蓝牙操作失败");
  else
    bt_schedule_refresh(ui);
}

static void bt_bind(GtkWidget *btn, const char *mac, const char *op) {
  g_object_set_data_full(G_OBJECT(btn), "mac", g_strdup(mac), g_free);
  g_object_set_data(G_OBJECT(btn), "op", (gpointer)op);
}

static GtkWidget *bt_row2(BtUi *ui, const char *name, const char *mac,
                          bool connected, bool nearby) {
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_size_request(row, -1, 44);
  GtkWidget *img = gtk_image_new_from_icon_name(
      connected ? "bluetooth-active-symbolic" : "bluetooth-symbolic",
      GTK_ICON_SIZE_BUTTON);
  GtkWidget *n = gtk_label_new(name);
  gtk_widget_set_halign(n, GTK_ALIGN_START);
  if (connected) {
    gtk_widget_set_name(img, "bt-connected");
    gtk_widget_set_name(n, "bt-connected");
  }
  gtk_box_pack_start(GTK_BOX(row), img, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(row), n, TRUE, TRUE, 0);
  if (!nearby) {
    GtkWidget *act = gtk_button_new_with_label(connected ? "断开" : "连接");
    gtk_widget_set_size_request(act, 72, 40);
    bt_bind(act, mac, connected ? "--disconnect" : "--connect");
    g_signal_connect(act, "clicked", G_CALLBACK(on_bt_cmd), ui);
    gtk_box_pack_start(GTK_BOX(row), act, FALSE, FALSE, 0);
    GtkWidget *rm = gtk_button_new_with_label("移除");
    gtk_widget_set_size_request(rm, 72, 40);
    g_object_set_data_full(G_OBJECT(rm), "device", g_strdup(name), g_free);
    g_object_set_data_full(G_OBJECT(rm), "mac", g_strdup(mac), g_free);
    g_object_set_data(G_OBJECT(rm), "row", row);
    g_signal_connect(rm, "clicked", G_CALLBACK(on_bt_remove), ui->app);
    gtk_box_pack_end(GTK_BOX(row), rm, FALSE, FALSE, 0);
  } else {
    GtkWidget *conn = gtk_button_new_with_label("连接");
    gtk_widget_set_size_request(conn, 72, 40);
    bt_bind(conn, mac, "--pair");
    g_signal_connect(conn, "clicked", G_CALLBACK(on_bt_cmd), ui);
    gtk_box_pack_end(GTK_BOX(row), conn, FALSE, FALSE, 0);
  }
  return row;
}

static bool parse_bt_list_line(char *line, char *mac, size_t mac_n, char *name,
                               size_t name_n, int *conn) {
  g_strstrip(line);
  char *p1 = strchr(line, '|');
  if (!p1)
    return false;
  *p1 = 0;
  g_strlcpy(mac, line, mac_n);
  char *p2 = strchr(p1 + 1, '|');
  if (!p2)
    return false;
  *p2 = 0;
  g_strlcpy(name, p1 + 1, name_n);
  char *p3 = strchr(p2 + 1, '|');
  if (!p3)
    return false;
  *conn = atoi(p2 + 1);
  return valid_bt_mac(mac);
}

static bool parse_bt_scan_line(char *line, char *mac, size_t mac_n, char *name,
                               size_t name_n) {
  g_strstrip(line);
  char *p1 = strchr(line, '|');
  if (!p1)
    return false;
  *p1 = 0;
  g_strlcpy(mac, line, mac_n);
  g_strlcpy(name, p1 + 1, name_n);
  g_strstrip(name);
  return valid_bt_mac(mac);
}

static void refresh_bt_lists(BtUi *ui) {
  if (!ui || !ui->paired)
    return;
  clear_box(ui->paired);
  char *argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", "--list", NULL};
  int st = -1;
  char *out = spawn_capture(argv, &st);
  bool any = false;
  if (out && st == 0) {
    char *save = NULL;
    for (char *line = strtok_r(out, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
      char mac[32], name[128];
      int conn = 0;
      if (!parse_bt_list_line(line, mac, sizeof(mac), name, sizeof(name), &conn))
        continue;
      gtk_box_pack_start(GTK_BOX(ui->paired),
                         bt_row2(ui, name[0] ? name : mac, mac, conn != 0, false),
                         FALSE, FALSE, 2);
      any = true;
    }
  }
  g_free(out);
  if (!any) {
    GtkWidget *lab =
        gtk_label_new(st == 0 ? "无已配对设备" : "无法读取已配对设备");
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(ui->paired), lab, FALSE, FALSE, 2);
  }
  gtk_widget_show_all(ui->paired);
}

static void fill_bt_nearby(BtUi *ui, const char *text) {
  if (!ui || !ui->nearby)
    return;
  clear_box(ui->nearby);
  bool any = false;
  if (text && *text) {
    char *dup = g_strdup(text);
    char *save = NULL;
    for (char *line = strtok_r(dup, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
      char mac[32], name[128];
      if (!parse_bt_scan_line(line, mac, sizeof(mac), name, sizeof(name)))
        continue;
      gtk_box_pack_start(GTK_BOX(ui->nearby),
                         bt_row2(ui, name[0] ? name : mac, mac, false, true),
                         FALSE, FALSE, 2);
      any = true;
    }
    g_free(dup);
  }
  if (!any) {
    GtkWidget *lab = gtk_label_new("未发现附近设备");
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(ui->nearby), lab, FALSE, FALSE, 2);
  }
  gtk_widget_show_all(ui->nearby);
}

static gboolean bt_refresh_idle(gpointer data) {
  BtUi *ui = data;
  ui->refresh_id = 0;
  if (!ui->syncing)
    refresh_bt_lists(ui);
  return G_SOURCE_REMOVE;
}

static void on_bt_power(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  BtUi *ui = data;
  if (ui->syncing)
    return;
  gboolean on = gtk_switch_get_active(GTK_SWITCH(obj));
  char *argv[] = {"/usr/local/thinos/bin/thinos-bt-pair", "--power",
                  on ? "on" : "off", NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(obj), on ? "打开蓝牙失败" : "关闭蓝牙失败");
  else if (on)
    bt_schedule_refresh(ui);
}

static void on_bt_destroy(GtkWidget *w, gpointer data) {
  (void)w;
  BtUi *ui = data;
  ui->syncing = true;
  if (ui->refresh_id) {
    g_source_remove(ui->refresh_id);
    ui->refresh_id = 0;
  }
}

static GtkWidget *page_bluetooth(ThinApp *app) {
  BtUi *ui = g_new0(BtUi, 1);
  ui->app = app;
  GtkWidget *box = page_frame();
  g_object_set_data_full(G_OBJECT(box), "bt-ui", ui, g_free);
  g_signal_connect(box, "destroy", G_CALLBACK(on_bt_destroy), ui);
  GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(top),
                     page_heading("bluetooth-active-symbolic", "蓝牙"), TRUE,
                     TRUE, 0);
  GtkWidget *sw = gtk_switch_new();
  gtk_switch_set_active(GTK_SWITCH(sw), TRUE);
  g_signal_connect(sw, "notify::active", G_CALLBACK(on_bt_power), ui);
  gtk_box_pack_end(GTK_BOX(top), sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), top, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("已配对"), FALSE, FALSE, 8);
  ui->paired = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  gtk_box_pack_start(GTK_BOX(box), ui->paired, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), field_label("附近"), FALSE, FALSE, 12);
  ui->nearby = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  GtkWidget *hint = gtk_label_new("点击「扫描并配对」查找附近设备");
  gtk_widget_set_halign(hint, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(ui->nearby), hint, FALSE, FALSE, 2);
  gtk_box_pack_start(GTK_BOX(box), ui->nearby, FALSE, FALSE, 0);
  refresh_bt_lists(ui);
  GtkWidget *scan = gtk_button_new_with_label("扫描并配对");
  gtk_widget_set_size_request(scan, -1, 44);
  g_signal_connect(scan, "clicked", G_CALLBACK(on_bt_scan), ui);
  gtk_box_pack_end(GTK_BOX(box), scan, FALSE, FALSE, 8);
  return box;
}

static int read_audio_volume(const char *kind, int fallback) {
  char *argv[] = {"/usr/local/thinos/bin/thinos-audio", "--get-volume",
                  (char *)kind, NULL};
  int st = -1;
  char *out = spawn_capture(argv, &st);
  int v = fallback;
  if (out && st == 0) {
    g_strstrip(out);
    if (out[0])
      v = atoi(out);
  }
  g_free(out);
  if (v < 0 || v > 100)
    v = fallback;
  return v;
}

static char *audio_default_name(const char *kind) {
  const char *flag = strcmp(kind, "source") == 0 ? "--get-default-source"
                                                 : "--get-default-sink";
  char *argv[] = {"/usr/local/thinos/bin/thinos-audio", (char *)flag, NULL};
  int st = -1;
  char *out = spawn_capture(argv, &st);
  if (!out || st != 0) {
    g_free(out);
    return NULL;
  }
  g_strstrip(out);
  return out;
}

static void fill_audio_combo(GtkComboBoxText *combo, const char *list_flag,
                            const char *current) {
  char *argv[] = {"/usr/local/thinos/bin/thinos-audio", (char *)list_flag, NULL};
  int st = -1;
  char *out = spawn_capture(argv, &st);
  bool any = false;
  if (out && st == 0) {
    char *save = NULL;
    for (char *line = strtok_r(out, "\n", &save); line;
         line = strtok_r(NULL, "\n", &save)) {
      g_strstrip(line);
      char *bar = strchr(line, '|');
      if (!bar || bar == line)
        continue;
      *bar = 0;
      const char *desc = bar + 1;
      if (!*desc)
        desc = line;
      gtk_combo_box_text_append(combo, line, desc);
      any = true;
    }
  }
  g_free(out);
  if (!any)
    gtk_combo_box_text_append_text(combo, "（无设备）");
  if (!(current && *current &&
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), current)))
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
}

static void on_audio_default(GtkComboBox *c, gpointer data) {
  const char *kind = data;
  const char *id = gtk_combo_box_get_active_id(c);
  if (!id || !*id)
    return;
  const char *flag =
      strcmp(kind, "source") == 0 ? "--set-default-source" : "--set-default-sink";
  char *argv[] = {"/usr/local/thinos/bin/thinos-audio", (char *)flag, (char *)id,
                  NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "切换音频设备失败");
}

static GtkWidget *page_sound(void) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(
      GTK_BOX(box), page_heading("audio-volume-medium-symbolic", "声音"), FALSE,
      FALSE, 0);
  GtkWidget *oc = gtk_combo_box_text_new();
  GtkWidget *ic = gtk_combo_box_text_new();
  char *def_out = audio_default_name("sink");
  char *def_in = audio_default_name("source");
  fill_audio_combo(GTK_COMBO_BOX_TEXT(oc), "--list-sinks", def_out);
  fill_audio_combo(GTK_COMBO_BOX_TEXT(ic), "--list-sources", def_in);
  g_free(def_out);
  g_free(def_in);
  gtk_box_pack_start(GTK_BOX(box), field_label("输出设备"), FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), oc, FALSE, FALSE, 4);
  GtkWidget *os =
      gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_range_set_value(GTK_RANGE(os), read_audio_volume("sink", 72));
  gtk_scale_set_draw_value(GTK_SCALE(os), TRUE);
  gtk_box_pack_start(GTK_BOX(box), field_label("输出音量"), FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), os, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("输入设备"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), ic, FALSE, FALSE, 4);
  GtkWidget *is =
      gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_range_set_value(GTK_RANGE(is), read_audio_volume("source", 55));
  gtk_scale_set_draw_value(GTK_SCALE(is), TRUE);
  gtk_box_pack_start(GTK_BOX(box), field_label("输入音量"), FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), is, FALSE, FALSE, 4);
  g_signal_connect(oc, "changed", G_CALLBACK(on_audio_default), "sink");
  g_signal_connect(ic, "changed", G_CALLBACK(on_audio_default), "source");
  g_signal_connect(os, "value-changed", G_CALLBACK(on_debounced_scale), "sink");
  g_signal_connect(is, "value-changed", G_CALLBACK(on_debounced_scale), "source");
  g_signal_connect(os, "destroy", G_CALLBACK(on_scale_destroy), NULL);
  g_signal_connect(is, "destroy", G_CALLBACK(on_scale_destroy), NULL);

  GtkWidget *mon = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(mon), gtk_label_new("监听麦克风"), TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(mon), gtk_switch_new(), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), mon, FALSE, FALSE, 8);
  GtkWidget *redir = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(redir), gtk_label_new("会话音频重定向"), TRUE, TRUE,
                     0);
  GtkWidget *rsw = gtk_switch_new();
  gtk_switch_set_active(GTK_SWITCH(rsw), TRUE);
  gtk_box_pack_end(GTK_BOX(redir), rsw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), redir, FALSE, FALSE, 4);

  gtk_box_pack_start(GTK_BOX(box), field_label("麦克风测试"), FALSE, FALSE, 8);
  GtkWidget *vu = gtk_progress_bar_new();
  gtk_widget_set_name(vu, "mic-vu");
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(vu), 0.55);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(vu), TRUE);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(vu), "55%");
  gtk_box_pack_start(GTK_BOX(box), vu, FALSE, FALSE, 4);
  return box;
}

static void on_display_mode(GtkComboBox *c, gpointer data) {
  (void)data;
  const char *mode = gtk_combo_box_get_active_id(c);
  if (!mode || !*mode)
    return;
  char *argv[] = {"/usr/local/thinos/bin/thinos-display", "--set-mode",
                  (char *)mode, NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "设置分辨率失败");
}

static void on_display_scale(GtkComboBox *c, gpointer data) {
  (void)data;
  const char *scale = gtk_combo_box_get_active_id(c);
  if (!scale || !*scale)
    return;
  char *argv[] = {"/usr/local/thinos/bin/thinos-display", "--set-scale",
                  (char *)scale, NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "设置缩放失败");
}

static void select_combo_id(GtkComboBox *c, const char *id) {
  if (!id || !*id || !gtk_combo_box_set_active_id(c, id))
    gtk_combo_box_set_active(c, 0);
}

static GtkWidget *page_display(ThinApp *app) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(GTK_BOX(box),
                     page_heading("video-display-symbolic", "画面"), FALSE,
                     FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), field_label("场景"), FALSE, FALSE, 0);
  const char *scenes[] = {"省流", "办公", "设计", "影音"};
  const char *descs[] = {"最低带宽", "日常文档与网页", "色彩优先",
                         "高帧率媒体"};
  const char *ids[] = {"poor", "office", "design", "media"};
  const char *cur = (app->default_profile && app->default_profile[0])
                        ? app->default_profile
                        : "office";
  GtkWidget *group = NULL;
  GtkWidget *radios[4] = {0};
  for (int i = 0; i < 4; i++) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget *radio =
        group ? gtk_radio_button_new_with_label_from_widget(
                    GTK_RADIO_BUTTON(group), scenes[i])
              : gtk_radio_button_new_with_label(NULL, scenes[i]);
    group = radio;
    radios[i] = radio;
    g_object_set_data(G_OBJECT(radio), "profile", (gpointer)ids[i]);
    if (strcmp(cur, ids[i]) == 0)
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio), TRUE);
    GtkWidget *d = gtk_label_new(descs[i]);
    gtk_widget_set_halign(d, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row), radio, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), d, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row, FALSE, FALSE, 4);
  }
  for (int i = 0; i < 4; i++)
    g_signal_connect(radios[i], "toggled", G_CALLBACK(on_profile_radio), app);

  char mode[32] = {0}, scale[8] = {0};
  char *get_argv[] = {"/usr/local/thinos/bin/thinos-display", "--get", NULL};
  int st = -1;
  char *info = spawn_capture(get_argv, &st);
  if (info && st == 0) {
    kv_copy(info, "mode", mode, sizeof(mode));
    kv_copy(info, "scale", scale, sizeof(scale));
  }
  g_free(info);
  char *br_argv[] = {"/usr/local/thinos/bin/thinos-display", "--get-brightness",
                     NULL};
  char *brs = spawn_capture(br_argv, &st);
  int brv = 70;
  if (brs && st == 0) {
    g_strstrip(brs);
    if (brs[0])
      brv = atoi(brs);
  }
  g_free(brs);
  if (brv < 0 || brv > 100)
    brv = 70;

  GtkWidget *rc = gtk_combo_box_text_new();
  GtkWidget *sc = gtk_combo_box_text_new();
  GtkWidget *fc = gtk_combo_box_text_new();
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(rc), "1920x1080", "1920 × 1080");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(rc), "1680x1050", "1680 × 1050");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(rc), "1280x720", "1280 × 720");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(sc), "100", "100%");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(sc), "125", "125%");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(sc), "150", "150%");
  const char *font_scale[] = {"100%", "125%", "150%"};
  for (int i = 0; i < 3; i++)
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(fc), font_scale[i]);
  select_combo_id(GTK_COMBO_BOX(rc), mode);
  select_combo_id(GTK_COMBO_BOX(sc), scale);
  gtk_combo_box_set_active(GTK_COMBO_BOX(fc), 0);
  gtk_box_pack_start(GTK_BOX(box), field_label("分辨率"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), rc, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("缩放"), FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), sc, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("字体缩放"), FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), fc, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("亮度"), FALSE, FALSE, 8);
  GtkWidget *br =
      gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_range_set_value(GTK_RANGE(br), brv);
  gtk_scale_set_draw_value(GTK_SCALE(br), TRUE);
  gtk_box_pack_start(GTK_BOX(box), br, FALSE, FALSE, 4);
  g_signal_connect(rc, "changed", G_CALLBACK(on_display_mode), NULL);
  g_signal_connect(sc, "changed", G_CALLBACK(on_display_scale), NULL);
  g_signal_connect(br, "value-changed", G_CALLBACK(on_debounced_scale),
                   "brightness");
  g_signal_connect(br, "destroy", G_CALLBACK(on_scale_destroy), NULL);
  return box;
}

static void on_ntp_changed(GtkEditable *e, gpointer data) {
  (void)data;
  GtkWidget *hint = g_object_get_data(G_OBJECT(e), "hint");
  const char *t = gtk_entry_get_text(GTK_ENTRY(e));
  if (!hint)
    return;
  if (!t || !*t)
    gtk_label_set_text(GTK_LABEL(hint), "请填写 NTP 主机名");
  else if (!thin_valid_hostname(t))
    gtk_label_set_text(GTK_LABEL(hint), "主机名仅允许字母、数字、. 与 -");
  else
    gtk_label_set_text(GTK_LABEL(hint), "");
}

static void on_tz_changed(GtkComboBox *c, gpointer data) {
  ThinApp *app = data;
  const char *tz = gtk_combo_box_get_active_id(c);
  if (!tz || (strcmp(tz, "Asia/Shanghai") != 0 && strcmp(tz, "UTC") != 0))
    return;
  char frag[96];
  snprintf(frag, sizeof(frag), "{\"timezone\":\"%s\"}", tz);
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  char *argv[] = {"/usr/local/thinos/bin/thinos-time", "--timezone", (char *)tz,
                  NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "设置时区失败");
}

static void on_ntp_switch(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  ThinApp *app = data;
  gboolean on = gtk_switch_get_active(GTK_SWITCH(obj));
  char frag[48];
  snprintf(frag, sizeof(frag), "{\"ntp_enable\":%s}", on ? "true" : "false");
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  char *argv[] = {"/usr/local/thinos/bin/thinos-time",
                  on ? "--ntp-enable" : "--ntp-disable", NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(obj), "设置 NTP 失败");
}

static void commit_ntp(GtkWidget *entry, ThinApp *app) {
  const char *host = gtk_entry_get_text(GTK_ENTRY(entry));
  if (!thin_valid_hostname(host))
    return;
  const char *done = g_object_get_data(G_OBJECT(entry), "applied");
  if (done && strcmp(done, host) == 0)
    return;
  char frag[320];
  snprintf(frag, sizeof(frag), "{\"ntp\":\"%s\"}", host);
  if (write_mac_overlay(frag))
    thin_banner_persist_hint(app->window);
  char *argv[] = {"/usr/local/thinos/bin/thinos-time", "--ntp", (char *)host,
                  NULL};
  if (spawn_status(argv) == 0)
    g_object_set_data_full(G_OBJECT(entry), "applied", g_strdup(host), g_free);
  else
    show_admin_err(entry, "设置 NTP 服务器失败");
}

static gboolean on_ntp_focus(GtkWidget *w, GdkEvent *e, gpointer data) {
  (void)e;
  commit_ntp(w, data);
  return FALSE;
}

static void on_ntp_activate(GtkEntry *e, gpointer data) {
  commit_ntp(GTK_WIDGET(e), data);
}

static void on_lang_changed(GtkComboBox *c, gpointer data) {
  (void)data;
  const char *lang = gtk_combo_box_get_active_id(c);
  if (!lang || !*lang)
    return;
  char *argv[] = {"/usr/local/thinos/bin/thinos-locale", "--set-lang",
                  (char *)lang, NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "设置语言失败");
}

static void on_keymap_changed(GtkComboBox *c, gpointer data) {
  (void)data;
  const char *km = gtk_combo_box_get_active_id(c);
  if (!km || !*km)
    return;
  char *argv[] = {"/usr/local/thinos/bin/thinos-locale", "--set-keymap",
                  (char *)km, NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(c), "设置键盘布局失败");
}

static void on_osk(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  (void)data;
  thin_osk_set_active(gtk_switch_get_active(GTK_SWITCH(obj)));
}

static void on_natural_scroll(GObject *obj, GParamSpec *ps, gpointer data) {
  (void)ps;
  (void)data;
  gboolean on = gtk_switch_get_active(GTK_SWITCH(obj));
  char *argv[] = {"/usr/local/thinos/bin/thinos-locale", "--set-natural-scroll",
                  on ? "on" : "off", NULL};
  if (spawn_status(argv) != 0)
    show_admin_err(GTK_WIDGET(obj), "设置自然滚动失败");
}

static GtkWidget *page_language(ThinApp *app) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(
      GTK_BOX(box), page_heading("input-keyboard-symbolic", "语言与输入"), FALSE,
      FALSE, 0);
  GtkWidget *lc = gtk_combo_box_text_new();
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(lc), "zh_CN.UTF-8", "中文");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(lc), "en_US.UTF-8", "English");
  gtk_box_pack_start(GTK_BOX(box), field_label("界面语言"), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), lc, FALSE, FALSE, 4);

  GtkWidget *tz = gtk_combo_box_text_new();
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tz), "Asia/Shanghai",
                            "Asia/Shanghai");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tz), "UTC", "UTC");
  gtk_box_pack_start(GTK_BOX(box), field_label("时区"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), tz, FALSE, FALSE, 4);

  GtkWidget *ntp_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(ntp_row), gtk_label_new("自动 NTP"), TRUE, TRUE, 0);
  GtkWidget *ntp_sw = gtk_switch_new();
  gtk_switch_set_active(GTK_SWITCH(ntp_sw), TRUE);
  gtk_box_pack_end(GTK_BOX(ntp_row), ntp_sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), ntp_row, FALSE, FALSE, 8);

  gtk_box_pack_start(GTK_BOX(box), field_label("NTP 服务器"), FALSE, FALSE, 4);
  GtkWidget *ntp = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(ntp), "主机名，如 ntp.aliyun.com");
  gtk_entry_set_max_length(GTK_ENTRY(ntp), 253);
  gtk_entry_set_text(GTK_ENTRY(ntp), "ntp.aliyun.com");
  g_object_set_data_full(G_OBJECT(ntp), "applied", g_strdup("ntp.aliyun.com"),
                         g_free);
  gtk_box_pack_start(GTK_BOX(box), ntp, FALSE, FALSE, 4);
  GtkWidget *ntp_hint = gtk_label_new("");
  gtk_widget_set_name(ntp_hint, "hint-error");
  gtk_widget_set_halign(ntp_hint, GTK_ALIGN_START);
  g_object_set_data(G_OBJECT(ntp), "hint", ntp_hint);
  g_signal_connect(ntp, "changed", G_CALLBACK(on_ntp_changed), NULL);
  g_signal_connect(ntp, "focus-out-event", G_CALLBACK(on_ntp_focus), app);
  g_signal_connect(ntp, "activate", G_CALLBACK(on_ntp_activate), app);
  gtk_box_pack_start(GTK_BOX(box), ntp_hint, FALSE, FALSE, 0);

  GtkWidget *kb = gtk_combo_box_text_new();
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(kb), "cn", "中文");
  gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(kb), "us", "英语（美国）");
  gtk_box_pack_start(GTK_BOX(box), field_label("键盘布局"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), kb, FALSE, FALSE, 4);

  char lang[64] = {0}, keymap[32] = {0};
  char *get_argv[] = {"/usr/local/thinos/bin/thinos-locale", "--get", NULL};
  int st = -1;
  char *info = spawn_capture(get_argv, &st);
  if (info && st == 0) {
    kv_copy(info, "lang", lang, sizeof(lang));
    kv_copy(info, "keymap", keymap, sizeof(keymap));
  }
  g_free(info);
  select_combo_id(GTK_COMBO_BOX(lc), lang[0] ? lang : "zh_CN.UTF-8");
  select_combo_id(GTK_COMBO_BOX(kb), keymap[0] ? keymap : "cn");
  gtk_combo_box_set_active_id(GTK_COMBO_BOX(tz), "Asia/Shanghai");

  gtk_box_pack_start(GTK_BOX(box), field_label("鼠标速度"), FALSE, FALSE, 8);
  GtkWidget *ms =
      gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_range_set_value(GTK_RANGE(ms), 50);
  gtk_box_pack_start(GTK_BOX(box), ms, FALSE, FALSE, 4);

  const char *swlabs[] = {"屏幕键盘", "触控板自然滚动", "重复键入"};
  gboolean swon[] = {FALSE, TRUE, TRUE};
  GtkWidget *sws[3] = {0};
  for (int i = 0; i < 3; i++) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(row), gtk_label_new(swlabs[i]), TRUE, TRUE, 0);
    GtkWidget *s = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(s), swon[i]);
    sws[i] = s;
    gtk_box_pack_end(GTK_BOX(row), s, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row, FALSE, FALSE, 6);
  }
  g_signal_connect(lc, "changed", G_CALLBACK(on_lang_changed), NULL);
  g_signal_connect(tz, "changed", G_CALLBACK(on_tz_changed), app);
  g_signal_connect(ntp_sw, "notify::active", G_CALLBACK(on_ntp_switch), app);
  g_signal_connect(kb, "changed", G_CALLBACK(on_keymap_changed), NULL);
  g_signal_connect(ms, "value-changed", G_CALLBACK(on_debounced_scale), "pointer");
  g_signal_connect(ms, "destroy", G_CALLBACK(on_scale_destroy), NULL);
  g_signal_connect(sws[0], "notify::active", G_CALLBACK(on_osk), NULL);
  g_signal_connect(sws[1], "notify::active", G_CALLBACK(on_natural_scroll), NULL);
  return box;
}

static GtkWidget *page_power(ThinApp *app) {
  GtkWidget *box = page_frame();
  gtk_box_pack_start(
      GTK_BOX(box), page_heading("system-shutdown-symbolic", "电源"), FALSE,
      FALSE, 0);
  const char *idle[] = {"1 分钟", "5 分钟", "15 分钟", "从不"};
  const char *susp[] = {"从不", "10 分钟", "30 分钟"};
  const char *disc[] = {"立即", "保持 10 分钟", "保持会话"};
  GtkWidget *c1 = gtk_combo_box_text_new();
  GtkWidget *c2 = gtk_combo_box_text_new();
  GtkWidget *c3 = gtk_combo_box_text_new();
  for (int i = 0; i < 4; i++)
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c1), idle[i]);
  for (int i = 0; i < 3; i++) {
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c2), susp[i]);
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c3), disc[i]);
  }
  int idle_idx = 1;
  if (app->idle_minutes == 1)
    idle_idx = 0;
  else if (app->idle_minutes == 5)
    idle_idx = 1;
  else if (app->idle_minutes == 15)
    idle_idx = 2;
  else if (app->idle_minutes == 0)
    idle_idx = 3;
  gtk_combo_box_set_active(GTK_COMBO_BOX(c1), idle_idx);
  gtk_combo_box_set_active(GTK_COMBO_BOX(c2), 0);
  gtk_combo_box_set_active(GTK_COMBO_BOX(c3), 1);
  g_signal_connect(c1, "changed", G_CALLBACK(on_idle_minutes), app);
  g_signal_connect(c2, "changed", G_CALLBACK(on_suspend_minutes), app);
  gtk_box_pack_start(GTK_BOX(box), field_label("空闲锁屏"), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), c1, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("空闲挂起"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), c2, FALSE, FALSE, 4);
  gtk_box_pack_start(GTK_BOX(box), field_label("会话断开后"), FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), c3, FALSE, FALSE, 4);

  GtkWidget *lid = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(lid), gtk_label_new("合盖时锁定本机"), TRUE, TRUE,
                     0);
  GtkWidget *lid_sw = gtk_switch_new();
  gtk_switch_set_active(GTK_SWITCH(lid_sw), TRUE);
  g_signal_connect(lid_sw, "notify::active", G_CALLBACK(on_lid_lock), app);
  gtk_box_pack_end(GTK_BOX(lid), lid_sw, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), lid, FALSE, FALSE, 12);

  GtkWidget *vdi = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(GTK_BOX(vdi),
                     gtk_label_new("本机关机时询问是否关闭 VDI 桌面"), TRUE,
                     TRUE, 0);
  gtk_box_pack_end(GTK_BOX(vdi), gtk_switch_new(), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), vdi, FALSE, FALSE, 8);

  /* Keep policy toggles for runtime wiring */
  GtkWidget *s = gtk_check_button_new_with_label("允许关机");
  GtkWidget *r = gtk_check_button_new_with_label("允许重启");
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(s), app->allow_shutdown);
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(r), app->allow_reboot);
  g_object_set_data(G_OBJECT(s), "key", "allow_shutdown");
  g_object_set_data(G_OBJECT(r), "key", "allow_reboot");
  g_signal_connect(s, "toggled", G_CALLBACK(on_power_policy), app);
  g_signal_connect(r, "toggled", G_CALLBACK(on_power_policy), app);
  gtk_box_pack_start(GTK_BOX(box), s, FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(box), r, FALSE, FALSE, 4);
  return box;
}

#define PERF_HIST 16

typedef struct {
  ThinApp *app;
  GtkWidget *card[4];
  GtkWidget *val[4];
  GtkWidget *bar[4];
  GtkWidget *detail_name;
  GtkWidget *detail_pct;
  GtkWidget *hist[PERF_HIST];
  GtkWidget *chip_val[4];
  int selected;
  double history[PERF_HIST];
  guint timer;
} PerfUi;

static void perf_select(PerfUi *ui, int idx) {
  ui->selected = idx;
  static const char *names[] = {"CPU", "内存", "网络", "会话"};
  for (int i = 0; i < 4; i++) {
    GtkStyleContext *ctx = gtk_widget_get_style_context(ui->card[i]);
    if (i == idx)
      gtk_style_context_add_class(ctx, "perf-selected");
    else
      gtk_style_context_remove_class(ctx, "perf-selected");
  }
  gtk_label_set_text(GTK_LABEL(ui->detail_name), names[idx]);
  const char *t = gtk_label_get_text(GTK_LABEL(ui->val[idx]));
  gtk_label_set_text(GTK_LABEL(ui->detail_pct), t ? t : "—");
}

static void on_perf_card(GtkButton *b, gpointer data) {
  PerfUi *ui = data;
  int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(b), "idx"));
  perf_select(ui, idx);
}

static int count_procs(void) {
  FILE *p = popen("ls -1 /proc 2>/dev/null | grep -E '^[0-9]+$' | wc -l", "r");
  if (!p)
    return 0;
  int n = 0;
  if (fscanf(p, "%d", &n) != 1)
    n = 0;
  pclose(p);
  return n;
}

static void format_mem_human(char *out, size_t n, int mem_pct) {
  FILE *f = fopen("/proc/meminfo", "r");
  long total_kb = 0, avail_kb = 0;
  if (f) {
    char key[64];
    long val;
    char unit[32];
    while (fscanf(f, "%63s %ld %31s", key, &val, unit) == 3) {
      if (strcmp(key, "MemTotal:") == 0)
        total_kb = val;
      else if (strcmp(key, "MemAvailable:") == 0)
        avail_kb = val;
    }
    fclose(f);
  }
  if (total_kb > 0) {
    double tot = total_kb / 1024.0 / 1024.0;
    double used = (total_kb - avail_kb) / 1024.0 / 1024.0;
    snprintf(out, n, "%.1f / %.0f GB", used, tot);
  } else if (mem_pct >= 0)
    snprintf(out, n, "%d%%", mem_pct);
  else
    g_strlcpy(out, "—", n);
}

static double net_bar_frac(int net_mbps) {
  if (net_mbps > 100)
    return 1.0;
  if (net_mbps > 0)
    return net_mbps / 100.0;
  if (net_mbps == 0)
    return 0.08;
  return 0.05;
}

static void format_net_mbps(char *out, size_t n, int net_mbps) {
  if (net_mbps >= 0)
    snprintf(out, n, "%d Mbps", net_mbps);
  else
    g_strlcpy(out, "—", n);
}

static void format_cpu_ghz(char *out, size_t n) {
  FILE *f = fopen("/proc/cpuinfo", "r");
  double mhz = 0;
  if (f) {
    char line[256];
    while (fgets(line, sizeof(line), f)) {
      if (strncmp(line, "cpu MHz", 7) == 0) {
        char *p = strchr(line, ':');
        if (p)
          mhz = strtod(p + 1, NULL);
        break;
      }
    }
    fclose(f);
  }
  if (mhz > 0)
    snprintf(out, n, "%.1f GHz", mhz / 1000.0);
  else
    g_strlcpy(out, "—", n);
}

static gboolean on_perf_tick(gpointer data) {
  PerfUi *ui = data;
  if (!gtk_widget_get_mapped(ui->card[0]))
    return G_SOURCE_CONTINUE;
  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  char buf[48];
  int cpu = m.cpu_pct >= 0 ? m.cpu_pct : 0;
  int mem = m.mem_pct >= 0 ? m.mem_pct : 0;

  snprintf(buf, sizeof(buf), "%d%%", cpu);
  gtk_label_set_text(GTK_LABEL(ui->val[0]), buf);
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui->bar[0]), cpu / 100.0);

  format_mem_human(buf, sizeof(buf), mem);
  gtk_label_set_text(GTK_LABEL(ui->val[1]), buf);
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui->bar[1]), mem / 100.0);

  format_net_mbps(buf, sizeof(buf), m.net_mbps);
  gtk_label_set_text(GTK_LABEL(ui->val[2]), buf);
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui->bar[2]),
                                net_bar_frac(m.net_mbps));

  if (m.net_ms >= 0)
    snprintf(buf, sizeof(buf), "%d ms", m.net_ms);
  else
    g_strlcpy(buf, "—", sizeof(buf));
  gtk_label_set_text(GTK_LABEL(ui->val[3]), buf);
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui->bar[3]),
                                m.net_ms >= 0 ? 0.25 : 0.05);

  memmove(ui->history, ui->history + 1,
          sizeof(ui->history[0]) * (PERF_HIST - 1));
  double focus = cpu / 100.0;
  if (ui->selected == 1)
    focus = mem / 100.0;
  else if (ui->selected == 2)
    focus = net_bar_frac(m.net_mbps);
  else if (ui->selected == 3)
    focus = m.net_ms >= 0 ? 0.3 : 0.05;
  ui->history[PERF_HIST - 1] = focus;
  for (int i = 0; i < PERF_HIST; i++)
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui->hist[i]),
                                  ui->history[i]);

  gtk_label_set_text(GTK_LABEL(ui->detail_pct),
                     gtk_label_get_text(GTK_LABEL(ui->val[ui->selected])));

  snprintf(buf, sizeof(buf), "%d%%", cpu);
  gtk_label_set_text(GTK_LABEL(ui->chip_val[0]), buf);
  format_cpu_ghz(buf, sizeof(buf));
  gtk_label_set_text(GTK_LABEL(ui->chip_val[1]), buf);
  snprintf(buf, sizeof(buf), "%d", count_procs());
  gtk_label_set_text(GTK_LABEL(ui->chip_val[2]), buf);
  format_net_mbps(buf, sizeof(buf), m.net_mbps);
  gtk_label_set_text(GTK_LABEL(ui->chip_val[3]), buf);
  return G_SOURCE_CONTINUE;
}

static void on_perf_destroy(GtkWidget *w, gpointer data) {
  (void)w;
  PerfUi *ui = data;
  if (ui->timer)
    g_source_remove(ui->timer);
  g_free(ui);
}

/* Penpot metric rail: title + value + bar (icon is secondary cue). */
static GtkWidget *perf_metric_card(PerfUi *ui, int idx, const char *icon,
                                   const char *title, const char *value,
                                   double frac, const char *bar_class) {
  GtkWidget *btn = gtk_button_new();
  gtk_style_context_add_class(gtk_widget_get_style_context(btn), "perf-card");
  gtk_widget_set_tooltip_text(btn, title);
  g_object_set_data(G_OBJECT(btn), "idx", GINT_TO_POINTER(idx));
  g_signal_connect(btn, "clicked", G_CALLBACK(on_perf_card), ui);

  GtkWidget *col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
  gtk_container_set_border_width(GTK_CONTAINER(col), 12);
  GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_box_pack_start(
      GTK_BOX(head),
      gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON), FALSE, FALSE,
      0);
  GtkWidget *t = gtk_label_new(title);
  gtk_widget_set_name(t, "perf-card-title");
  gtk_widget_set_halign(t, GTK_ALIGN_START);
  gtk_box_pack_start(GTK_BOX(head), t, TRUE, TRUE, 0);
  GtkWidget *v = gtk_label_new(value);
  gtk_widget_set_name(v, "perf-value");
  gtk_widget_set_halign(v, GTK_ALIGN_START);
  GtkWidget *bar = gtk_progress_bar_new();
  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), frac);
  gtk_widget_set_size_request(bar, -1, 8);
  if (bar_class)
    gtk_style_context_add_class(gtk_widget_get_style_context(bar), bar_class);
  gtk_box_pack_start(GTK_BOX(col), head, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(col), v, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(col), bar, FALSE, FALSE, 0);
  gtk_container_add(GTK_CONTAINER(btn), col);
  ui->card[idx] = btn;
  ui->val[idx] = v;
  ui->bar[idx] = bar;
  return btn;
}

/* Foot chips: caption above value (Penpot 利用率/速度/进程/码率). */
static GtkWidget *perf_chip(const char *caption, GtkWidget **val_out,
                            const char *initial) {
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
  gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
  gtk_widget_set_hexpand(box, TRUE);
  GtkWidget *c = gtk_label_new(caption);
  gtk_widget_set_name(c, "perf-chip-cap");
  GtkWidget *v = gtk_label_new(initial);
  gtk_widget_set_name(v, "perf-chip-val");
  gtk_box_pack_start(GTK_BOX(box), c, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), v, FALSE, FALSE, 0);
  *val_out = v;
  return box;
}

static GtkWidget *page_perf(ThinApp *app) {
  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  thin_sample_host_metrics(&m);
  int cpu = m.cpu_pct >= 0 ? m.cpu_pct : 0;
  int mem = m.mem_pct >= 0 ? m.mem_pct : 0;
  char cpu_s[16], mem_s[48], net_s[24], sess_s[24], ghz_s[24], proc_s[16];
  snprintf(cpu_s, sizeof(cpu_s), "%d%%", cpu);
  format_mem_human(mem_s, sizeof(mem_s), mem);
  format_net_mbps(net_s, sizeof(net_s), m.net_mbps);
  if (m.net_ms >= 0)
    snprintf(sess_s, sizeof(sess_s), "%d ms", m.net_ms);
  else
    g_strlcpy(sess_s, "—", sizeof(sess_s));
  format_cpu_ghz(ghz_s, sizeof(ghz_s));
  snprintf(proc_s, sizeof(proc_s), "%d", count_procs());

  PerfUi *ui = g_new0(PerfUi, 1);
  ui->app = app;
  /* Seed a readable sparkline even when instantaneous CPU is low. */
  static const double seed[] = {0.22, 0.35, 0.28, 0.55, 0.42, 0.38, 0.61,
                                0.48, 0.33, 0.52, 0.44, 0.58, 0.36, 0.49,
                                0.41, 0.57};
  for (int i = 0; i < PERF_HIST; i++) {
    double base = seed[i % (int)G_N_ELEMENTS(seed)];
    ui->history[i] = CLAMP(base * 0.65 + (cpu / 100.0) * 0.35, 0.08, 1.0);
  }

  GtkWidget *box = page_frame();
  gtk_widget_set_name(box, "perf-page");
  g_signal_connect(box, "destroy", G_CALLBACK(on_perf_destroy), ui);
  gtk_box_pack_start(
      GTK_BOX(box),
      page_heading("power-profile-performance-symbolic", "性能"), FALSE, FALSE,
      0);

  /* Penpot: metric rail | detail chart */
  GtkWidget *split = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);

  GtkWidget *rail = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_size_request(rail, 220, -1);
  gtk_box_pack_start(
      GTK_BOX(rail),
      perf_metric_card(ui, 0, "computer-symbolic", "CPU", cpu_s, cpu / 100.0,
                       "perf-bar-cpu"),
      FALSE, FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(rail),
      perf_metric_card(ui, 1, "drive-harddisk-symbolic", "内存", mem_s,
                       mem / 100.0, "perf-bar-mem"),
      FALSE, FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(rail),
      perf_metric_card(ui, 2, "network-transmit-receive-symbolic", "网络", net_s,
                       net_bar_frac(m.net_mbps), "perf-bar-net"),
      FALSE, FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(rail),
      perf_metric_card(ui, 3, "preferences-desktop-remote-desktop-symbolic",
                       "SPICE 会话", sess_s,
                       m.net_ms >= 0 ? 0.25 : 0.05, "perf-bar-sess"),
      FALSE, FALSE, 0);

  GtkWidget *detail = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
  gtk_widget_set_name(detail, "perf-detail");
  gtk_widget_set_hexpand(detail, TRUE);
  gtk_widget_set_vexpand(detail, TRUE);
  GtkWidget *dhead = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  ui->detail_name = gtk_label_new("CPU");
  gtk_widget_set_name(ui->detail_name, "perf-detail-name");
  gtk_label_set_xalign(GTK_LABEL(ui->detail_name), 0.0f);
  gtk_widget_set_halign(ui->detail_name, GTK_ALIGN_START);
  ui->detail_pct = gtk_label_new(cpu_s);
  gtk_widget_set_name(ui->detail_pct, "perf-detail-pct");
  gtk_widget_set_halign(ui->detail_pct, GTK_ALIGN_END);
  gtk_box_pack_start(GTK_BOX(dhead), ui->detail_name, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(dhead), ui->detail_pct, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(detail), dhead, FALSE, FALSE, 0);

  GtkWidget *hist = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_widget_set_halign(hist, GTK_ALIGN_FILL);
  gtk_widget_set_valign(hist, GTK_ALIGN_END);
  gtk_widget_set_size_request(hist, -1, 160);
  gtk_widget_set_margin_top(hist, 8);
  gtk_widget_set_margin_bottom(hist, 8);
  for (int i = 0; i < PERF_HIST; i++) {
    GtkWidget *p = gtk_progress_bar_new();
    gtk_orientable_set_orientation(GTK_ORIENTABLE(p), GTK_ORIENTATION_VERTICAL);
    gtk_widget_set_size_request(p, 12, 140);
    gtk_widget_set_valign(p, GTK_ALIGN_END);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(p), ui->history[i]);
    gtk_style_context_add_class(gtk_widget_get_style_context(p), "perf-hist");
    ui->hist[i] = p;
    gtk_box_pack_start(GTK_BOX(hist), p, TRUE, TRUE, 0);
  }
  gtk_box_pack_start(GTK_BOX(detail), hist, TRUE, TRUE, 0);

  /* Penpot foot: 利用率 / 速度 / 进程 / 码率 */
  GtkWidget *chips = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_name(chips, "perf-chips");
  gtk_widget_set_halign(chips, GTK_ALIGN_FILL);
  gtk_box_pack_start(GTK_BOX(chips), perf_chip("利用率", &ui->chip_val[0], cpu_s),
                     TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(chips), perf_chip("速度", &ui->chip_val[1], ghz_s),
                     TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(chips),
                     perf_chip("进程", &ui->chip_val[2], proc_s), TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(chips),
                     perf_chip("码率", &ui->chip_val[3], net_s), TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(detail), chips, FALSE, FALSE, 0);

  gtk_box_pack_start(GTK_BOX(split), rail, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(split), detail, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(box), split, TRUE, TRUE, 0);

  perf_select(ui, 0);
  ui->timer = g_timeout_add_seconds(2, on_perf_tick, ui);
  return box;
}

static GtkWidget *about_row(const char *k, const char *v) {
  GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
  gtk_widget_set_size_request(row, -1, 40);
  GtkWidget *kl = gtk_label_new(k);
  GtkWidget *vl = gtk_label_new(v);
  gtk_widget_set_halign(kl, GTK_ALIGN_START);
  gtk_widget_set_halign(vl, GTK_ALIGN_END);
  gtk_box_pack_start(GTK_BOX(row), kl, TRUE, TRUE, 0);
  gtk_box_pack_end(GTK_BOX(row), vl, FALSE, FALSE, 0);
  return row;
}

static GtkWidget *page_about(ThinApp *app) {
  (void)app;
  char hn[128] = {0};
  gethostname(hn, sizeof(hn) - 1);
  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  char hw[96];
  snprintf(hw, sizeof(hw), "%s · 内存占用 %d%%",
           hn[0] ? hn : "ThinOS", m.mem_pct >= 0 ? m.mem_pct : 0);
  char *ver_file = thin_read_file("/etc/thinos/version");
  char ver[128];
  g_strlcpy(ver, "ThinOS", sizeof(ver));
  if (ver_file) {
    char *nl = strchr(ver_file, '\n');
    if (nl)
      *nl = 0;
    g_strstrip(ver_file);
    if (ver_file[0])
      g_strlcpy(ver, ver_file, sizeof(ver));
    free(ver_file);
  }

  GtkWidget *box = page_frame();
  gtk_box_pack_start(GTK_BOX(box),
                     page_heading("help-about-symbolic", "关于"), FALSE, FALSE,
                     0);
  GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_name(card, "admin-form-card");
  gtk_container_set_border_width(GTK_CONTAINER(card), 16);
  gtk_box_pack_start(GTK_BOX(card), about_row("版本", ver), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), about_row("镜像", "squashfs · Debian 13"),
                     FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(card), about_row("渠道", "stable"), FALSE, FALSE,
                     0);
  gtk_box_pack_start(GTK_BOX(card), about_row("本机", hw), FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), card, FALSE, FALSE, 0);
  return box;
}

static GtkWidget *make_admin_page(ThinApp *app, const char *name) {
  if (strcmp(name, "连接") == 0)
    return page_connect(app);
  if (strcmp(name, "网络") == 0)
    return page_network(app);
  if (strcmp(name, "USB") == 0)
    return page_usb(app);
  if (strcmp(name, "蓝牙") == 0)
    return page_bluetooth(app);
  if (strcmp(name, "声音") == 0)
    return page_sound();
  if (strcmp(name, "画面") == 0)
    return page_display(app);
  if (strcmp(name, "语言与输入") == 0)
    return page_language(app);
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
  if (GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "is-group")))
    return;
  const char *name = g_object_get_data(G_OBJECT(row), "page");
  if (!name)
    name = g_object_get_data(G_OBJECT(row), "nav-name");
  if (name)
    gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack), name);
}

static void add_group_header(GtkListBox *list, const char *title) {
  GtkWidget *row = gtk_list_box_row_new();
  gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
  gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
  g_object_set_data(G_OBJECT(row), "is-group", GINT_TO_POINTER(1));
  GtkWidget *lab = gtk_label_new(title);
  gtk_widget_set_name(lab, "admin-group");
  gtk_label_set_xalign(GTK_LABEL(lab), 0.0f);
  gtk_container_add(GTK_CONTAINER(row), lab);
  gtk_container_add(GTK_CONTAINER(list), row);
}

static void add_nav_row(GtkListBox *list, const char *name, const char *icon) {
  GtkWidget *row = gtk_list_box_row_new();
  gtk_widget_set_size_request(row, 200, 40);
  GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_container_set_border_width(GTK_CONTAINER(box), 4);
  if (icon)
    gtk_box_pack_start(
        GTK_BOX(box),
        gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON), FALSE, FALSE,
        0);
  GtkWidget *lab = gtk_label_new(name);
  gtk_label_set_xalign(GTK_LABEL(lab), 0.0f);
  gtk_box_pack_start(GTK_BOX(box), lab, TRUE, TRUE, 0);
  gtk_container_add(GTK_CONTAINER(row), box);
  g_object_set_data(G_OBJECT(row), "page", (gpointer)name);
  g_object_set_data(G_OBJECT(row), "nav-name", (gpointer)name);
  gtk_container_add(GTK_CONTAINER(list), row);
}

void thin_admin_fill(ThinApp *app) {
  /* screens.c may already create sidebar+stack inside #admin-window */
  bool preexisting = app->admin_sidebar && app->admin_stack;

  if (!preexisting) {
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(sw, 210, -1);
    app->admin_sidebar = gtk_list_box_new();
    gtk_widget_set_name(app->admin_sidebar, "admin-sidebar");
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->admin_sidebar),
                                    GTK_SELECTION_BROWSE);
    gtk_container_add(GTK_CONTAINER(sw), app->admin_sidebar);
    app->admin_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app->admin_stack),
                                  GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(app->admin_stack), 140);
    gtk_widget_set_hexpand(app->admin_stack, TRUE);
    gtk_widget_set_vexpand(app->admin_stack, TRUE);
    gtk_box_pack_start(GTK_BOX(hbox), sw, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), app->admin_stack, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(app->admin), hbox, TRUE, TRUE, 0);
  }

  /* clear old children if re-filling */
  GList *rows =
      gtk_container_get_children(GTK_CONTAINER(app->admin_sidebar));
  for (GList *l = rows; l; l = l->next)
    gtk_widget_destroy(GTK_WIDGET(l->data));
  g_list_free(rows);

  static const char *icons[] = {
      "network-server-symbolic",
      "network-wired-symbolic",
      "bluetooth-active-symbolic",
      "drive-removable-media-symbolic",
      "audio-volume-medium-symbolic",
      "video-display-symbolic",
      "input-keyboard-symbolic",
      "system-shutdown-symbolic",
      "power-profile-performance-symbolic",
      "help-about-symbolic",
  };

  add_group_header(GTK_LIST_BOX(app->admin_sidebar), "连接");
  for (int i = 0; i < ADMIN_NAV_COUNT; i++) {
    if (i == 2)
      add_group_header(GTK_LIST_BOX(app->admin_sidebar), "设备");
    if (i == 5)
      add_group_header(GTK_LIST_BOX(app->admin_sidebar), "显示与输入");
    if (i == 7)
      add_group_header(GTK_LIST_BOX(app->admin_sidebar), "系统");
    const char *name = ADMIN_NAV_LABELS[i];
    if (!gtk_stack_get_child_by_name(GTK_STACK(app->admin_stack), name)) {
      GtkWidget *page = make_admin_page(app, name);
      GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
      gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),
                                     GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
      gtk_container_add(GTK_CONTAINER(sw), page);
      gtk_stack_add_named(GTK_STACK(app->admin_stack), sw, name);
    }
    add_nav_row(GTK_LIST_BOX(app->admin_sidebar), name, icons[i]);
  }

  g_signal_handlers_disconnect_by_func(app->admin_sidebar,
                                       G_CALLBACK(on_admin_nav), app);
  g_signal_connect(app->admin_sidebar, "row-selected", G_CALLBACK(on_admin_nav),
                   app);
  gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack),
                                   ADMIN_NAV_LABELS[0]);
  /* select first selectable row (skip group headers) */
  GList *all = gtk_container_get_children(GTK_CONTAINER(app->admin_sidebar));
  for (GList *l = all; l; l = l->next) {
    GtkListBoxRow *row = GTK_LIST_BOX_ROW(l->data);
    if (!GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "is-group"))) {
      gtk_list_box_select_row(GTK_LIST_BOX(app->admin_sidebar), row);
      break;
    }
  }
  g_list_free(all);
  gtk_widget_show_all(app->admin_sidebar);
  gtk_widget_show_all(app->admin_stack);
}

void thin_admin_open_page(ThinApp *app, const char *page) {
  if (!app || !page)
    return;
  /* Remember where to return without clearing session credentials. */
  const char *vis =
      app->stack ? gtk_stack_get_visible_child_name(GTK_STACK(app->stack))
                 : NULL;
  if (vis && strcmp(vis, "lock") == 0)
    app->admin_return = SCREEN_LOCK;
  else if (app->session_active)
    app->admin_return = SCREEN_LOCK;
  else
    app->admin_return = SCREEN_LOGIN;

  GtkWidget *d = gtk_dialog_new_with_buttons(
      "管理员", GTK_WINDOW(app->window), GTK_DIALOG_MODAL, "取消",
      GTK_RESPONSE_CANCEL, "确定", GTK_RESPONSE_OK, NULL);
  gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
  GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(d));
  GtkWidget *entry = gtk_entry_new();
  gtk_entry_set_visibility(GTK_ENTRY(entry), FALSE);
  gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "请输入管理员口令");
  gtk_entry_set_max_length(GTK_ENTRY(entry), 128);
  gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
  gtk_widget_set_size_request(entry, 280, 44);
  gtk_box_pack_start(GTK_BOX(content), gtk_label_new("打开设置需要管理员口令"),
                     FALSE, FALSE, 8);
  gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 8);
  gtk_widget_show_all(d);
  bool ok = false;
  if (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_OK) {
    const char *pw = gtk_entry_get_text(GTK_ENTRY(entry));
    ok = thin_verify_admin_password(app, pw);
    if (!ok)
      thin_set_login_hint(app, "管理员口令错误", false);
  }
  gtk_entry_set_text(GTK_ENTRY(entry), "");
  gtk_widget_destroy(d);
  if (!ok)
    return;

  thin_admin_fill(app);
  thin_app_show(app, SCREEN_ADMIN);
  if (app->admin_stack)
    gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack), page);
  if (app->admin_sidebar) {
    GList *rows =
        gtk_container_get_children(GTK_CONTAINER(app->admin_sidebar));
    for (GList *l = rows; l; l = l->next) {
      GtkWidget *row = l->data;
      const char *name = g_object_get_data(G_OBJECT(row), "page");
      if (name && strcmp(name, page) == 0) {
        gtk_list_box_select_row(GTK_LIST_BOX(app->admin_sidebar),
                                GTK_LIST_BOX_ROW(row));
        break;
      }
    }
    g_list_free(rows);
  }
}
