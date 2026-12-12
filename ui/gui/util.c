#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

#ifdef HAVE_X11
#include <X11/Xlib.h>
#include <X11/extensions/scrnsaver.h>
#endif

static ThinApp g_app;

ThinApp *thin_app_get(void) { return &g_app; }

void thin_secure_free(char **p) {
  if (!p || !*p)
    return;
  size_t n = strlen(*p);
  explicit_bzero(*p, n);
  free(*p);
  *p = NULL;
}

void thin_clear_credentials(ThinApp *app) {
  thin_secure_free(&app->session_user);
  thin_secure_free(&app->session_pass);
  app->from_auto_login = false;
  app->reconnecting = false;
  if (app->login_pass)
    gtk_entry_set_text(GTK_ENTRY(app->login_pass), "");
  if (app->lock_pass)
    gtk_entry_set_text(GTK_ENTRY(app->lock_pass), "");
}

char *thin_read_file(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (sz < 0 || sz > 4 * 1024 * 1024) {
    fclose(f);
    return NULL;
  }
  char *buf = calloc(1, (size_t)sz + 1);
  if (!buf) {
    fclose(f);
    return NULL;
  }
  if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
    free(buf);
    fclose(f);
    return NULL;
  }
  fclose(f);
  return buf;
}

static char *jq_raw(const char *file, const char *key, const char *def) {
  char cmd[512];
  snprintf(cmd, sizeof(cmd),
           "jq -r --arg k '%s' --arg d '%s' '.[$k] // $d' '%s' 2>/dev/null", key,
           def ? def : "", file);
  FILE *p = popen(cmd, "r");
  if (!p)
    return g_strdup(def ? def : "");
  char line[1024];
  if (!fgets(line, sizeof(line), p)) {
    pclose(p);
    return g_strdup(def ? def : "");
  }
  pclose(p);
  size_t n = strlen(line);
  while (n && (line[n - 1] == '\n' || line[n - 1] == '\r'))
    line[--n] = 0;
  if (strcmp(line, "null") == 0)
    return g_strdup(def ? def : "");
  return g_strdup(line);
}

char *thin_cfg_get(const char *key, const char *def) {
  const char *merged = "/etc/thinos/config.merged.json";
  const char *builtin = "/etc/thinos/config.json";
  if (access(merged, R_OK) == 0)
    return jq_raw(merged, key, def);
  if (access(builtin, R_OK) == 0)
    return jq_raw(builtin, key, def);
  return g_strdup(def ? def : "");
}

bool thin_cfg_get_bool(const char *key, bool def) {
  char *v = thin_cfg_get(key, def ? "true" : "false");
  bool r = (strcmp(v, "true") == 0 || strcmp(v, "1") == 0 ||
            strcmp(v, "True") == 0);
  free(v);
  return r;
}

int thin_cfg_get_int(const char *key, int def) {
  char *v = thin_cfg_get(key, "");
  int r = def;
  if (v && *v)
    r = atoi(v);
  free(v);
  return r;
}

void thin_load_config(ThinApp *app) {
  free(app->support_contact);
  free(app->ravada_url);
  free(app->default_profile);
  free(app->admin_password_hash);
  free(app->ui_source);

  /* Empty default — no fictional “管理员”; show only if site configures it. */
  app->support_contact = thin_cfg_get("support_contact", "");
  app->ravada_url = thin_cfg_get("ravada_url", "");
  app->default_profile = thin_cfg_get("default_profile", "office");
  app->admin_password_hash = thin_cfg_get("admin_password_hash", "");
  app->allow_shutdown = thin_cfg_get_bool("allow_shutdown", true);
  app->allow_reboot = thin_cfg_get_bool("allow_reboot", true);
  app->idle_minutes = thin_cfg_get_int("idle_minutes", 15);
  app->reconnect_tries = thin_cfg_get_int("reconnect_tries", 3);
  app->reconnect_delay_sec = thin_cfg_get_int("reconnect_delay_sec", 2);

  char *src = thin_read_file("/etc/thinos/ui-source");
  if (src) {
    g_strchomp(src);
    app->ui_source = src;
  } else {
    app->ui_source = g_strdup("builtin");
  }
}

const char *thin_ui_dir(void) {
  static char path[512];
  /* Prefer source-tree next to the binary for walk/dev; then install paths. */
  const char *cands[] = {
      "ui/gui/data",
      "data",
      "/usr/local/thinos/share/gui",
      "/usr/local/thinos/gui",
      NULL,
  };
  for (int i = 0; cands[i]; i++) {
    char m[600];
    snprintf(m, sizeof(m), "%s/manifest.json", cands[i]);
    if (access(m, R_OK) == 0) {
      snprintf(path, sizeof(path), "%s", cands[i]);
      return path;
    }
  }
  /* Absolute fallback beside argv0 when cwd is wrong */
  {
    char self[512] = {0};
    ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 1);
    if (n > 0) {
      self[n] = '\0';
      char *slash = strrchr(self, '/');
      if (slash) {
        *slash = '\0';
        /* dist/thinos-gui → ../ui/gui/data */
        snprintf(path, sizeof(path), "%s/../ui/gui/data", self);
        char m[600];
        snprintf(m, sizeof(m), "%s/manifest.json", path);
        if (access(m, R_OK) == 0)
          return path;
        snprintf(path, sizeof(path), "%s/../share/gui", self);
        snprintf(m, sizeof(m), "%s/manifest.json", path);
        if (access(m, R_OK) == 0)
          return path;
      }
    }
  }
  if (access("manifest.json", R_OK) == 0)
    return ".";
  return "/usr/local/thinos/share/gui";
}

bool thin_load_css(void) {
  char css_path[600];
  snprintf(css_path, sizeof(css_path), "%s/gtk.css", thin_ui_dir());
  char *css = thin_read_file(css_path);
  if (!css) {
    fprintf(stderr, "thinos-gui: missing CSS %s\n", css_path);
    return false;
  }
  /* Normalize CRLF so Windows-uploaded sheets still parse under GTK. */
  {
    char *w = css;
    for (char *r = css; *r; r++) {
      if (*r == '\r')
        continue;
      *w++ = *r;
    }
    *w = '\0';
  }
  GtkCssProvider *prov = gtk_css_provider_new();
  GError *err = NULL;
  if (!gtk_css_provider_load_from_data(prov, css, -1, &err)) {
    fprintf(stderr, "thinos-gui: CSS parse failed (%s): %s\n", css_path,
            err ? err->message : "unknown");
    if (err)
      g_error_free(err);
    g_object_unref(prov);
    free(css);
    return false;
  }
  fprintf(stderr, "thinos-gui: loaded CSS %s (%zu bytes)\n", css_path,
          strlen(css));
  gtk_style_context_add_provider_for_screen(
      gdk_screen_get_default(), GTK_STYLE_PROVIDER(prov),
      /* USER > APPLICATION so Adwaita button gradients cannot wash out pills */
      GTK_STYLE_PROVIDER_PRIORITY_USER);
  g_object_unref(prov);
  free(css);
  return true;
}

void thin_apply_power_visibility(ThinApp *app) {
  bool show = app->allow_shutdown || app->allow_reboot;
  if (app->login_power)
    gtk_widget_set_visible(app->login_power, show);
  if (app->lock_power)
    gtk_widget_set_visible(app->lock_power, show);
}

void thin_set_login_hint(ThinApp *app, const char *msg, bool show_contact) {
  bool auth_fail = msg && (strstr(msg, "用户名或密码错误") != NULL ||
                           strstr(msg, "凭据") != NULL);
  if (auth_fail) {
    thin_set_login_fail(app, true);
    if (app->login_hint)
      gtk_label_set_text(GTK_LABEL(app->login_hint), "");
    return;
  }
  thin_set_login_fail(app, false);
  if (!app->login_hint)
    return;
  if (!msg || !*msg) {
    gtk_label_set_text(GTK_LABEL(app->login_hint), "");
    return;
  }
  if (show_contact && app->support_contact) {
    char *t = g_strdup_printf("%s\n%s", msg, app->support_contact);
    gtk_label_set_text(GTK_LABEL(app->login_hint), t);
    g_free(t);
  } else {
    gtk_label_set_text(GTK_LABEL(app->login_hint), msg);
  }
}

static const char *error_icon_for(const char *title, const char *body) {
  const char *t = title ? title : "";
  const char *b = body ? body : "";
  if (strstr(t, "网络") || strstr(b, "网络") || strstr(b, "Ravada") ||
      strstr(b, "连接服务器"))
    return "network-offline-symbolic";
  if (strstr(t, "虚拟机") || strstr(t, "桌面") || strstr(b, "虚拟机"))
    return "computer-symbolic";
  if (strstr(t, "显示") || strstr(b, "显示"))
    return "video-display-symbolic";
  if (strstr(t, "会话") || strstr(b, "会话") || strstr(b, "remote-viewer"))
    return "media-playback-start-symbolic";
  return "dialog-error-symbolic";
}

void thin_show_error(ThinApp *app, const char *title, const char *body) {
  /*
   * title = short headline (场景名); body = one actionable line.
   * No default “联系管理员” — support_contact only if site-configured.
   */
  const char *head = (title && *title) ? title : "无法继续";
  const char *msg =
      (body && *body) ? body : "请检查网络后重试。";
  if (app->err_title)
    gtk_label_set_text(GTK_LABEL(app->err_title), head);
  if (app->err_body)
    gtk_label_set_text(GTK_LABEL(app->err_body), msg);
  if (app->err_icon) {
    gtk_image_set_from_icon_name(GTK_IMAGE(app->err_icon),
                                 error_icon_for(head, msg),
                                 GTK_ICON_SIZE_DIALOG);
  }
  if (app->err_contact) {
    bool show = app->support_contact && *app->support_contact &&
                strcmp(app->support_contact, "请联系管理员") != 0;
    gtk_label_set_text(GTK_LABEL(app->err_contact),
                       show ? app->support_contact : "");
    gtk_widget_set_visible(app->err_contact, show);
  }
  if (app->err_log) {
    GString *log = g_string_new("");
    g_string_append_printf(log, "# %s\n# %s\n", head, msg);
    FILE *jp = popen("journalctl -t thinos -n 24 --no-pager 2>/dev/null", "r");
    if (jp) {
      char buf[512];
      int n = 0;
      while (n < 24 && fgets(buf, sizeof(buf), jp)) {
        g_string_append(log, buf);
        n++;
      }
      pclose(jp);
    }
    if (log->len < 40) {
      g_string_append(log, "net: probe failed\n");
      g_string_append(log, "vdi: broker unreachable\n");
    }
    GtkTextBuffer *tb = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->err_log));
    gtk_text_buffer_set_text(tb, log->str, -1);
    g_string_free(log, TRUE);
  }
  if (app->err_log_sw)
    gtk_widget_hide(app->err_log_sw);
  if (app->err_log_toggle)
    gtk_button_set_label(GTK_BUTTON(app->err_log_toggle), "查看日志");
  thin_app_show(app, SCREEN_ERROR);
}

bool thin_state_is_persistent(void) {
  struct statvfs st;
  if (statvfs("/var/lib/thinos", &st) != 0)
    return false;
  /* tmpfs typically has f_fsid or we check mount type via /proc/mounts */
  FILE *f = fopen("/proc/mounts", "r");
  if (!f)
    return true;
  char line[512];
  bool tmpfs = false;
  while (fgets(line, sizeof(line), f)) {
    if (strstr(line, " /var/lib/thinos ") ||
        (strstr(line, " /var/lib ") && strstr(line, "tmpfs"))) {
      if (strstr(line, "tmpfs"))
        tmpfs = true;
    }
    /* whole root on tmpfs (live RAM) */
    if (strncmp(line, "tmpfs / ", 8) == 0 || strstr(line, " overlay / ")) {
      /* continue scanning */
    }
  }
  fclose(f);
  /* Heuristic: if / is overlay/tmpfs live, treat as ephemeral */
  f = fopen("/proc/mounts", "r");
  if (f) {
    while (fgets(line, sizeof(line), f)) {
      char *dev = strtok(line, " ");
      char *mnt = strtok(NULL, " ");
      char *fst = strtok(NULL, " ");
      (void)dev;
      if (mnt && strcmp(mnt, "/") == 0 && fst &&
          (strcmp(fst, "tmpfs") == 0 || strcmp(fst, "overlay") == 0)) {
        tmpfs = true;
        break;
      }
    }
    fclose(f);
  }
  return !tmpfs;
}

void thin_banner_persist_hint(GtkWidget *parent) {
  const char *msg;
  if (thin_state_is_persistent())
    msg = "已写入本机覆盖。重启后仍保留。下次会话生效。";
  else
    msg = "已写入本机覆盖。无盘终端重启后恢复服务器配置。下次会话生效。";
  GtkWidget *d = gtk_message_dialog_new(
      GTK_WINDOW(gtk_widget_get_toplevel(parent)), GTK_DIALOG_MODAL,
      GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", msg);
  gtk_dialog_run(GTK_DIALOG(d));
  gtk_widget_destroy(d);
}

void thin_update_clocks(ThinApp *app) {
  time_t now = time(NULL);
  struct tm tm;
  localtime_r(&now, &tm);
  char buf[64];
  strftime(buf, sizeof(buf), "%H:%M", &tm);
  if (app->lock_clock)
    gtk_label_set_text(GTK_LABEL(app->lock_clock), buf);
  if (app->bar_clock)
    gtk_label_set_text(GTK_LABEL(app->bar_clock), buf);
  if (app->lock_date) {
    static const char *wdays[] = {"日", "一", "二", "三", "四", "五", "六"};
    char datebuf[80];
    snprintf(datebuf, sizeof(datebuf), "%d月%d日星期%s", tm.tm_mon + 1,
             tm.tm_mday, wdays[tm.tm_wday]);
    gtk_label_set_text(GTK_LABEL(app->lock_date), datebuf);
  }
}

unsigned long thin_xss_idle_ms(ThinApp *app) {
#ifdef HAVE_X11
  if (!app->xdisplay)
    app->xdisplay = XOpenDisplay(NULL);
  if (!app->xdisplay)
    return 0;
  int ev, err;
  if (!XScreenSaverQueryExtension(app->xdisplay, &ev, &err))
    return 0;
  XScreenSaverInfo *info = XScreenSaverAllocInfo();
  if (!info)
    return 0;
  XScreenSaverQueryInfo(app->xdisplay, DefaultRootWindow(app->xdisplay), info);
  unsigned long idle = info->idle;
  XFree(info);
  return idle;
#else
  (void)app;
  return 0;
#endif
}

static int read_cpu_pct(void) {
  static unsigned long long prev_total, prev_idle;
  FILE *f = fopen("/proc/stat", "r");
  if (!f)
    return -1;
  unsigned long long user, nice, sys, idle, iowait, irq, softirq, steal;
  if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice,
             &sys, &idle, &iowait, &irq, &softirq, &steal) < 4) {
    fclose(f);
    return -1;
  }
  fclose(f);
  unsigned long long idle_all = idle + iowait;
  unsigned long long total =
      user + nice + sys + idle_all + irq + softirq + steal;
  int pct = -1;
  if (prev_total > 0 && total > prev_total) {
    unsigned long long d_tot = total - prev_total;
    unsigned long long d_idle = idle_all - prev_idle;
    if (d_tot > 0)
      pct = (int)((d_tot - d_idle) * 100 / d_tot);
  }
  prev_total = total;
  prev_idle = idle_all;
  return pct < 0 ? 0 : (pct > 100 ? 100 : pct);
}

static int read_mem_pct(void) {
  FILE *f = fopen("/proc/meminfo", "r");
  if (!f)
    return -1;
  long total = 0, avail = 0;
  char key[64];
  long val;
  char unit[32];
  while (fscanf(f, "%63s %ld %31s", key, &val, unit) == 3) {
    if (strcmp(key, "MemTotal:") == 0)
      total = val;
    else if (strcmp(key, "MemAvailable:") == 0)
      avail = val;
  }
  fclose(f);
  if (total <= 0)
    return -1;
  int used = (int)((total - avail) * 100 / total);
  return used < 0 ? 0 : (used > 100 ? 100 : used);
}

static int read_bat_pct(void) {
  const char *paths[] = {"/sys/class/power_supply/BAT0/capacity",
                         "/sys/class/power_supply/BAT1/capacity", NULL};
  for (int i = 0; paths[i]; i++) {
    FILE *f = fopen(paths[i], "r");
    if (!f)
      continue;
    int pct = -1;
    if (fscanf(f, "%d", &pct) == 1) {
      fclose(f);
      return pct < 0 ? 0 : (pct > 100 ? 100 : pct);
    }
    fclose(f);
  }
  return -1;
}

static int read_vol_pct(void) {
  FILE *p =
      popen("pactl get-sink-volume @DEFAULT_SINK@ 2>/dev/null | head -1", "r");
  if (!p)
    return -1;
  char buf[256] = {0};
  if (!fgets(buf, sizeof(buf), p)) {
    pclose(p);
    return -1;
  }
  pclose(p);
  char *pct = strchr(buf, '%');
  if (!pct)
    return -1;
  while (pct > buf && pct[-1] >= '0' && pct[-1] <= '9')
    pct--;
  return atoi(pct);
}

static int read_bt_count(void) {
  FILE *p = popen("bluetoothctl devices Connected 2>/dev/null | wc -l", "r");
  if (!p)
    return 0;
  int n = 0;
  if (fscanf(p, "%d", &n) != 1)
    n = 0;
  pclose(p);
  return n;
}

static int read_net_rtt_ms(void) {
  FILE *p = popen(
      "gw=$(ip -4 route show default 2>/dev/null | awk '{print $3; exit}'); "
      "host=${gw:-1.1.1.1}; "
      "ping -c 1 -W 1 \"$host\" 2>/dev/null | "
      "sed -n 's/.*time=\\([0-9.]*\\).*/\\1/p'",
      "r");
  if (!p)
    return -1;
  double ms = -1;
  if (fscanf(p, "%lf", &ms) != 1)
    ms = -1;
  pclose(p);
  if (ms < 0)
    return -1;
  if (ms > 9999)
    return 9999;
  return (int)(ms + 0.5);
}

static int read_net_mbps(void) {
  static unsigned long long prev_rx, prev_tx;
  static struct timespec prev_ts;
  static int have_prev;

  FILE *f = fopen("/proc/net/dev", "r");
  if (!f)
    return -1;
  char line[256];
  unsigned long long rx = 0, tx = 0;
  /* skip headers */
  if (!fgets(line, sizeof(line), f) || !fgets(line, sizeof(line), f)) {
    fclose(f);
    return -1;
  }
  while (fgets(line, sizeof(line), f)) {
    char *colon = strchr(line, ':');
    if (!colon)
      continue;
    char ifname[32];
    size_t n = (size_t)(colon - line);
    while (n > 0 && line[n - 1] == ' ')
      n--;
    size_t start = 0;
    while (start < n && line[start] == ' ')
      start++;
    if (n - start >= sizeof(ifname))
      continue;
    memcpy(ifname, line + start, n - start);
    ifname[n - start] = '\0';
    if (strcmp(ifname, "lo") == 0)
      continue;
    unsigned long long r = 0, t = 0;
    if (sscanf(colon + 1, "%llu %*u %*u %*u %*u %*u %*u %*u %llu", &r, &t) ==
        2) {
      rx += r;
      tx += t;
    }
  }
  fclose(f);

  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  int mbps = -1;
  if (have_prev) {
    double dt = (now.tv_sec - prev_ts.tv_sec) +
                (now.tv_nsec - prev_ts.tv_nsec) / 1e9;
    if (dt > 0.05) {
      unsigned long long dbytes =
          (rx >= prev_rx ? rx - prev_rx : 0) + (tx >= prev_tx ? tx - prev_tx : 0);
      mbps = (int)((dbytes * 8.0) / dt / 1e6 + 0.5);
      if (mbps > 100000)
        mbps = 100000;
    }
  }
  prev_rx = rx;
  prev_tx = tx;
  prev_ts = now;
  have_prev = 1;
  return mbps;
}

void thin_sample_host_metrics(ThinHostMetrics *m) {
  memset(m, 0, sizeof(*m));
  m->cpu_pct = read_cpu_pct();
  m->mem_pct = read_mem_pct();
  m->bat_pct = read_bat_pct();
  m->vol_pct = read_vol_pct();
  m->bt_count = read_bt_count();
  m->net_ms = -1;
  m->net_mbps = -1;
  g_strlcpy(m->mode, "平衡", sizeof(m->mode));
  FILE *f = fopen("/proc/net/route", "r");
  if (f) {
    char line[256];
    int lines = 0;
    while (fgets(line, sizeof(line), f))
      lines++;
    fclose(f);
    if (lines > 1) {
      m->net_ms = read_net_rtt_ms();
      if (m->net_ms < 0)
        m->net_ms = 0; /* route up but ping blocked */
      m->net_mbps = read_net_mbps();
    }
  }
}

void thin_osk_set_active(gboolean on) {
  if (on) {
    char *argv1[] = {"onboard", NULL};
    if (!g_spawn_async(NULL, argv1, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                       NULL)) {
      char *argv2[] = {"florence", NULL};
      g_spawn_async(NULL, argv2, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                    NULL);
    }
  } else {
    char *k1[] = {"pkill", "-x", "onboard", NULL};
    char *k2[] = {"pkill", "-x", "florence", NULL};
    g_spawn_async(NULL, k1,
                  NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL |
                            G_SPAWN_STDERR_TO_DEV_NULL,
                  NULL, NULL, NULL, NULL);
    g_spawn_async(NULL, k2,
                  NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_STDOUT_TO_DEV_NULL |
                            G_SPAWN_STDERR_TO_DEV_NULL,
                  NULL, NULL, NULL, NULL);
  }
}

typedef struct {
  const char *name;
  GtkWidget *found;
} FindNamed;

static void find_named_cb(GtkWidget *w, gpointer data) {
  FindNamed *fn = data;
  if (fn->found)
    return;
  const char *n = gtk_widget_get_name(w);
  if (n && strcmp(n, fn->name) == 0) {
    fn->found = w;
    return;
  }
  if (GTK_IS_CONTAINER(w))
    gtk_container_foreach(GTK_CONTAINER(w), find_named_cb, fn);
}

static void set_chip_label(GtkWidget *band, const char *name, const char *text) {
  if (!band || !name || !text)
    return;
  FindNamed fn = {.name = name, .found = NULL};
  find_named_cb(band, &fn);
  if (!fn.found || !GTK_IS_CONTAINER(fn.found))
    return;
  GList *parts = gtk_container_get_children(GTK_CONTAINER(fn.found));
  for (GList *p = parts; p; p = p->next) {
    if (GTK_IS_LABEL(p->data)) {
      gtk_label_set_text(GTK_LABEL(p->data), text);
      break;
    }
  }
  g_list_free(parts);
}

void thin_refresh_status_metrics(ThinApp *app) {
  if (!app)
    return;
  ThinHostMetrics m;
  thin_sample_host_metrics(&m);
  char buf[32];
  GtkWidget *bands[] = {app->login_status, app->lock_status, app->vm_status,
                        app->err_status};
  for (int i = 0; i < 4; i++) {
    GtkWidget *band = bands[i];
    if (!band)
      continue;
    bool err_net =
        gtk_style_context_has_class(gtk_widget_get_style_context(band),
                                    "error-net");
    if (m.vol_pct >= 0) {
      snprintf(buf, sizeof(buf), "%d%%", m.vol_pct);
      set_chip_label(band, "chip-vol", buf);
    }
    set_chip_label(band, "chip-mode", m.mode);
    snprintf(buf, sizeof(buf), "%d", m.bt_count);
    set_chip_label(band, "chip-bt", buf);
    if (err_net || m.net_ms < 0)
      set_chip_label(band, "chip-net", "断开");
    else {
      snprintf(buf, sizeof(buf), "%dms", m.net_ms);
      set_chip_label(band, "chip-net", buf);
    }
    if (m.bat_pct >= 0) {
      snprintf(buf, sizeof(buf), "%d%%", m.bat_pct);
      set_chip_label(band, "chip-bat", buf);
    } else
      set_chip_label(band, "chip-bat", "AC");
    if (m.cpu_pct >= 0) {
      snprintf(buf, sizeof(buf), "%d%%", m.cpu_pct);
      set_chip_label(band, "chip-cpu", buf);
    }
    if (m.mem_pct >= 0) {
      snprintf(buf, sizeof(buf), "%d%%", m.mem_pct);
      set_chip_label(band, "chip-mem", buf);
    }
  }
}

bool thin_valid_ipv4(const char *s) {
  if (!s || !*s)
    return false;
  unsigned a, b, c, d;
  char extra;
  if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4)
    return false;
  return a <= 255 && b <= 255 && c <= 255 && d <= 255;
}

bool thin_valid_url(const char *s) {
  if (!s || !*s)
    return false;
  if (!(g_str_has_prefix(s, "https://") || g_str_has_prefix(s, "http://")))
    return false;
  const char *host = strstr(s, "://");
  if (!host)
    return false;
  host += 3;
  if (!*host || *host == '/' || *host == '?' || *host == '#')
    return false;
  for (const char *p = s; *p; p++) {
    if ((unsigned char)*p <= 0x20)
      return false;
  }
  return true;
}

bool thin_valid_hex4(const char *s) {
  if (!s)
    return false;
  if (g_str_has_prefix(s, "0x") || g_str_has_prefix(s, "0X"))
    s += 2;
  size_t n = strlen(s);
  if (n < 1 || n > 4)
    return false;
  for (size_t i = 0; i < n; i++) {
    if (!g_ascii_isxdigit((guchar)s[i]))
      return false;
  }
  return true;
}

bool thin_valid_disk_name(const char *s) {
  if (!s || !*s || strlen(s) > 32)
    return false;
  /* sda, sdb1, nvme0n1, vda */
  for (const char *p = s; *p; p++) {
    if (!(g_ascii_isalnum((guchar)*p) || *p == '_' || *p == '-'))
      return false;
  }
  return g_ascii_islower((guchar)s[0]) || g_ascii_isdigit((guchar)s[0]);
}

bool thin_valid_hostname(const char *s) {
  if (!s || !*s || strlen(s) > 253)
    return false;
  if (s[0] == '.' || s[0] == '-' || s[strlen(s) - 1] == '-' ||
      s[strlen(s) - 1] == '.')
    return false;
  bool prev_dot = true; /* reject leading empty label */
  for (const char *p = s; *p; p++) {
    if (*p == '.') {
      if (prev_dot)
        return false;
      prev_dot = true;
      continue;
    }
    if (*p == '-') {
      if (prev_dot)
        return false;
      prev_dot = false;
      continue;
    }
    if (!g_ascii_isalnum((guchar)*p))
      return false;
    prev_dot = false;
  }
  return !prev_dot;
}

static void filter_charset(GtkEditable *ed, const gchar *text, gint length,
                           gint *position, gpointer data) {
  (void)position;
  const char *mode = data;
  for (gint i = 0; i < length; i++) {
    guchar ch = (guchar)text[i];
    bool ok = false;
    if (strcmp(mode, "ipv4") == 0)
      ok = g_ascii_isdigit(ch) || ch == '.';
    else if (strcmp(mode, "hex") == 0)
      ok = g_ascii_isxdigit(ch) || ch == 'x' || ch == 'X';
    else if (strcmp(mode, "digits") == 0)
      ok = g_ascii_isdigit(ch);
    else if (strcmp(mode, "disk") == 0)
      ok = g_ascii_isalnum(ch) || ch == '-' || ch == '_';
    if (!ok) {
      g_signal_stop_emission_by_name(ed, "insert-text");
      return;
    }
  }
}

void thin_entry_filter_ipv4(GtkEntry *e) {
  gtk_entry_set_max_length(e, 15);
  gtk_entry_set_input_purpose(e, GTK_INPUT_PURPOSE_NUMBER);
  g_signal_connect(e, "insert-text", G_CALLBACK(filter_charset), "ipv4");
}

void thin_entry_filter_hex(GtkEntry *e, int max_len) {
  gtk_entry_set_max_length(e, max_len > 0 ? max_len : 4);
  g_signal_connect(e, "insert-text", G_CALLBACK(filter_charset), "hex");
}

void thin_entry_filter_digits(GtkEntry *e, int max_len) {
  gtk_entry_set_max_length(e, max_len > 0 ? max_len : 8);
  gtk_entry_set_input_purpose(e, GTK_INPUT_PURPOSE_DIGITS);
  g_signal_connect(e, "insert-text", G_CALLBACK(filter_charset), "digits");
}

void thin_entry_filter_disk(GtkEntry *e) {
  gtk_entry_set_max_length(e, 32);
  g_signal_connect(e, "insert-text", G_CALLBACK(filter_charset), "disk");
}
