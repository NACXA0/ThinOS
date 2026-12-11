#include "app.h"

#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static gboolean splash_done(gpointer data) {
  ThinApp *app = data;
  /* auto.login */
  const char *paths[] = {"/etc/thinos/credentials/auto.login",
                         "/boot/efi/thinos/auto.login", "/boot/thinos/auto.login",
                         NULL};
  for (int i = 0; paths[i]; i++) {
    if (access(paths[i], R_OK) != 0)
      continue;
    char *raw = thin_read_file(paths[i]);
    if (!raw)
      continue;
    char *user = NULL, *pass = NULL;
    if (raw[0] == '{') {
      /* jq */
      char cmd[512];
      snprintf(cmd, sizeof(cmd),
               "jq -r '.username // .user // empty' '%s'", paths[i]);
      FILE *p = popen(cmd, "r");
      char ubuf[256] = {0}, pbuf[256] = {0};
      if (p) {
        if (fgets(ubuf, sizeof(ubuf), p))
          g_strchomp(ubuf);
        pclose(p);
      }
      snprintf(cmd, sizeof(cmd),
               "jq -r '.password // .token // empty' '%s'", paths[i]);
      p = popen(cmd, "r");
      if (p) {
        if (fgets(pbuf, sizeof(pbuf), p))
          g_strchomp(pbuf);
        pclose(p);
      }
      if (ubuf[0] && pbuf[0]) {
        user = g_strdup(ubuf);
        pass = g_strdup(pbuf);
      }
    } else {
      char *nl = strchr(raw, '\n');
      if (nl) {
        *nl = 0;
        user = g_strdup(raw);
        char *rest = nl + 1;
        g_strchomp(rest);
        pass = g_strdup(rest);
      }
    }
    free(raw);
    if (user && pass) {
      app->from_auto_login = true;
      thin_begin_connect(app, user, pass, NULL, false);
      thin_secure_free(&pass);
      g_free(user);
      return G_SOURCE_REMOVE;
    }
    g_free(user);
    thin_secure_free(&pass);
  }
  thin_app_show(app, SCREEN_LOGIN);
  return G_SOURCE_REMOVE;
}

static gboolean walk_next(gpointer data);

static void take_shot(ThinApp *app, const char *name) {
  if (!app->screenshot_dir)
    return;
  GtkWidget *w = app->window;
  gtk_widget_show_all(w);
  while (gtk_events_pending())
    gtk_main_iteration();
  gint width, height;
  gtk_window_get_size(GTK_WINDOW(w), &width, &height);
  cairo_surface_t *surf =
      cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
  cairo_t *cr = cairo_create(surf);
  gdk_cairo_set_source_window(cr, gtk_widget_get_window(w), 0, 0);
  cairo_paint(cr);
  char path[512];
  snprintf(path, sizeof(path), "%s/%s.png", app->screenshot_dir, name);
  cairo_surface_write_to_png(surf, path);
  cairo_destroy(cr);
  cairo_surface_destroy(surf);
  fprintf(stderr, "screenshot %s\n", path);
}

static int walk_step;

static gboolean walk_next(gpointer data) {
  ThinApp *app = data;
  const char *names[] = {"splash", "login",  "connecting", "vm_select",
                         "error",  "lock",   "admin"};
  if (walk_step >= SCREEN_COUNT) {
    if (app->gapp)
      g_application_quit(G_APPLICATION(app->gapp));
    return G_SOURCE_REMOVE;
  }
  thin_app_show(app, (ThinScreen)walk_step);
  if (walk_step == SCREEN_CONNECTING)
    gtk_spinner_start(GTK_SPINNER(app->conn_spinner));
  if (walk_step == SCREEN_VM_SELECT)
    thin_populate_vm_grid(app, "1|桌面A|active\n2|桌面B|shutdown\n");
  if (walk_step == SCREEN_ERROR)
    thin_show_error(app, "网络错误", "无法连接 Ravada。");
  if (walk_step == SCREEN_LOCK) {
    app->lock_is_cover = false;
    thin_app_show(app, SCREEN_LOCK);
  }
  gtk_widget_show_all(app->window);
  while (gtk_events_pending())
    gtk_main_iteration();
  take_shot(app, names[walk_step]);
  walk_step++;
  return G_SOURCE_CONTINUE;
}

static void on_activate(GtkApplication *gapp, gpointer user_data) {
  ThinApp *app = user_data;
  app->gapp = gapp;

  thin_load_config(app);

  /* ui_format gate */
  char manifest[600];
  snprintf(manifest, sizeof(manifest), "%s/manifest.json", thin_ui_dir());
  int fmt = UI_FORMAT_CURRENT;
  if (access(manifest, R_OK) == 0) {
    char *v = NULL;
    char cmd[700];
    snprintf(cmd, sizeof(cmd), "jq -r '.ui_format // 0' '%s'", manifest);
    FILE *p = popen(cmd, "r");
    char buf[32] = {0};
    if (p) {
      if (fgets(buf, sizeof(buf), p))
        fmt = atoi(buf);
      pclose(p);
    }
    (void)v;
  }
  app->ui_format_loaded = fmt;
  if (fmt != UI_FORMAT_CURRENT) {
    fprintf(stderr, "thinos-gui: ui_format %d unsupported; using builtin\n",
            fmt);
    /* thin_ui_dir still points at share; builtin path same layout in image */
  }

  thin_load_css();

  app->window = gtk_application_window_new(gapp);
  gtk_window_set_title(GTK_WINDOW(app->window), "ThinOS");
  gtk_window_set_decorated(GTK_WINDOW(app->window), FALSE);
  gtk_window_fullscreen(GTK_WINDOW(app->window));

  thin_build_screens(app);
  thin_build_session_bar(app);
  gtk_container_add(GTK_CONTAINER(app->window), app->stack);
  thin_apply_power_visibility(app);

  if (app->ui_source && strcmp(app->ui_source, "server") != 0)
    gtk_label_set_text(GTK_LABEL(app->login_builtin_note),
                       "当前使用内置界面");

  gtk_widget_show_all(app->window);
  thin_app_show(app, SCREEN_SPLASH);

  if (app->walk_states) {
    walk_step = 0;
    g_timeout_add(400, walk_next, app);
  } else {
    g_timeout_add(800, splash_done, app);
  }
}

int main(int argc, char **argv) {
  ThinApp *app = thin_app_get();
  memset(app, 0, sizeof(*app));

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--walk-states") == 0)
      app->walk_states = true;
    else if (strcmp(argv[i], "--screenshot-dir") == 0 && i + 1 < argc)
      app->screenshot_dir = g_strdup(argv[++i]);
  }

  GtkApplication *gapp =
      gtk_application_new("local.thinos.gui", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(gapp, "activate", G_CALLBACK(on_activate), app);
  int status = g_application_run(G_APPLICATION(gapp), 0, NULL);
  thin_stop_session(app, true);
  thin_clear_credentials(app);
  g_object_unref(gapp);
  return status;
}
