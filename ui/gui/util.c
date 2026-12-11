#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

  app->support_contact = thin_cfg_get("support_contact", "请联系管理员");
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
  const char *cands[] = {
      "/usr/local/thinos/share/gui",
      "/usr/local/thinos/gui",
      "ui/gui/data",
      "data",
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
  /* prefer source-tree relative to binary cwd during walk-states */
  if (access("manifest.json", R_OK) == 0)
    return ".";
  return "/usr/local/thinos/share/gui";
}

bool thin_load_css(void) {
  char css_path[600];
  snprintf(css_path, sizeof(css_path), "%s/gtk.css", thin_ui_dir());
  char *css = thin_read_file(css_path);
  if (!css)
    return false;
  GtkCssProvider *prov = gtk_css_provider_new();
  gtk_css_provider_load_from_data(prov, css, -1, NULL);
  gtk_style_context_add_provider_for_screen(
      gdk_screen_get_default(), GTK_STYLE_PROVIDER(prov),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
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

void thin_show_error(ThinApp *app, const char *title, const char *body) {
  if (app->err_title)
    gtk_label_set_text(GTK_LABEL(app->err_title), title ? title : "错误");
  if (app->err_body)
    gtk_label_set_text(GTK_LABEL(app->err_body), body ? body : "");
  if (app->err_contact)
    gtk_label_set_text(GTK_LABEL(app->err_contact),
                       app->support_contact ? app->support_contact : "");
  if (app->err_log) {
    GString *log = g_string_new(body ? body : "");
    g_string_append(log, "\n\n");
    FILE *jp = popen("journalctl -t thinos -n 40 --no-pager 2>/dev/null", "r");
    if (jp) {
      char buf[512];
      int n = 0;
      while (n < 40 && fgets(buf, sizeof(buf), jp)) {
        g_string_append(log, buf);
        n++;
      }
      pclose(jp);
      if (n == 0)
        g_string_append(log, "（无 journal 记录）\n");
    }
    GtkTextBuffer *tb = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->err_log));
    gtk_text_buffer_set_text(tb, log->str, -1);
    g_string_free(log, TRUE);
  }
  if (app->err_log_sw)
    gtk_widget_show(app->err_log_sw);
  if (app->err_log_toggle)
    gtk_button_set_label(GTK_BUTTON(app->err_log_toggle), "收起日志");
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
