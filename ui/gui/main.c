#include "app.h"
#include "admin_nav.h"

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

static void settle_ui(GtkWidget *w) {
  if (w) {
    gtk_widget_show_all(w);
    gtk_widget_queue_draw(w);
  }
  for (int i = 0; i < 30; i++) {
    while (gtk_events_pending())
      gtk_main_iteration();
    g_usleep(10000);
  }
  GdkDisplay *dpy = gdk_display_get_default();
  if (dpy)
    gdk_display_sync(dpy);
}

static void take_shot_widget(ThinApp *app, GtkWidget *w, const char *name) {
  if (!app->screenshot_dir || !w)
    return;
  settle_ui(w);
  GdkWindow *gw = gtk_widget_get_window(w);
  if (!gw)
    return;
  gint width = gdk_window_get_width(gw);
  gint height = gdk_window_get_height(gw);
  if (width < 2 || height < 2)
    return;
  char path[512];
  snprintf(path, sizeof(path), "%s/%s.png", app->screenshot_dir, name);
  /* pixbuf capture is more reliable than cairo source-window for GTK stacks */
  GdkPixbuf *pb = gdk_pixbuf_get_from_window(gw, 0, 0, width, height);
  if (pb) {
    gdk_pixbuf_save(pb, path, "png", NULL, NULL);
    g_object_unref(pb);
  } else {
    cairo_surface_t *surf =
        cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    cairo_t *cr = cairo_create(surf);
    gdk_cairo_set_source_window(cr, gw, 0, 0);
    cairo_paint(cr);
    cairo_surface_write_to_png(surf, path);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }
  fprintf(stderr, "screenshot %s (%dx%d)\n", path, width, height);
}

static void take_shot(ThinApp *app, const char *name) {
  take_shot_widget(app, app->window, name);
}

static int walk_step;

/* Main screens + each admin sidebar page + power dialog + QS + power popover. */
#define WALK_ADMIN_BASE SCREEN_COUNT
#define WALK_ADMIN_END (SCREEN_COUNT + ADMIN_NAV_COUNT)
#define WALK_POWER WALK_ADMIN_END
#define WALK_QS (WALK_POWER + 1)
#define WALK_POWER_POP (WALK_QS + 1)
#define WALK_TOTAL (WALK_POWER_POP + 1)

static gboolean walk_next(gpointer data) {
  ThinApp *app = data;
  static const char *names[] = {"splash", "login",  "connecting", "vm_select",
                                "error",  "lock",   "admin"};
  /* Filenames follow Penpot / ADMIN_NAV order (蓝牙 before USB). */
  static const char *admin_files[] = {
      "admin-connect",   "admin-network", "admin-bluetooth", "admin-usb",
      "admin-sound",     "admin-display", "admin-language",  "admin-power",
      "admin-performance", "admin-about"};

  if (walk_step >= WALK_TOTAL) {
    if (app->gapp)
      g_application_quit(G_APPLICATION(app->gapp));
    return G_SOURCE_REMOVE;
  }

  if (walk_step < SCREEN_COUNT) {
    if (walk_step == SCREEN_VM_SELECT)
      thin_populate_vm_grid(app, "1|桌面A|active\n2|桌面B|shutdown\n");
    if (walk_step == SCREEN_ERROR)
      thin_show_error(app, "无法连接服务器", "请检查网络后重试。");
    if (walk_step == SCREEN_LOCK)
      app->lock_is_cover = false;
    thin_app_show(app, (ThinScreen)walk_step);
    if (walk_step == SCREEN_CONNECTING)
      gtk_spinner_start(GTK_SPINNER(app->conn_spinner));
    /* Ensure stack child is realized before capture */
    {
      const char *cn = names[walk_step];
      gtk_stack_set_visible_child_name(GTK_STACK(app->stack), cn);
    }
    settle_ui(app->window);
    take_shot(app, names[walk_step]);
  } else if (walk_step < WALK_ADMIN_END) {
    int i = walk_step - SCREEN_COUNT;
    thin_app_show(app, SCREEN_ADMIN);
    settle_ui(app->window);
    if (app->admin_stack)
      gtk_stack_set_visible_child_name(GTK_STACK(app->admin_stack),
                                       ADMIN_NAV_LABELS[i]);
    if (app->admin_sidebar) {
      GList *rows =
          gtk_container_get_children(GTK_CONTAINER(app->admin_sidebar));
      for (GList *l = rows; l; l = l->next) {
        GtkWidget *row = l->data;
        const char *page = g_object_get_data(G_OBJECT(row), "page");
        if (page && strcmp(page, ADMIN_NAV_LABELS[i]) == 0) {
          gtk_list_box_select_row(GTK_LIST_BOX(app->admin_sidebar),
                                  GTK_LIST_BOX_ROW(row));
          break;
        }
      }
      g_list_free(rows);
    }
    settle_ui(app->window);
    take_shot(app, admin_files[i]);
  } else if (walk_step == WALK_POWER) {
    /* Power countdown dialog (本机关机确认) over login */
    app->allow_shutdown = true;
    app->allow_reboot = true;
    thin_app_show(app, SCREEN_LOGIN);
    settle_ui(app->window);
    thin_show_power_dialog(app, SCREEN_LOGIN);
    settle_ui(app->window);
    GList *toplevels = gtk_window_list_toplevels();
    GtkWidget *dlg = NULL;
    for (GList *l = toplevels; l; l = l->next) {
      GtkWidget *tw = l->data;
      if (tw != app->window && gtk_widget_get_visible(tw) &&
          GTK_IS_DIALOG(tw)) {
        dlg = tw;
        break;
      }
    }
    g_list_free(toplevels);
    take_shot_widget(app, dlg ? dlg : app->window, "power-menu");
    if (dlg)
      gtk_widget_destroy(dlg);
  } else if (walk_step == WALK_QS) {
    /* QS card — data-driven metrics popover anchored to status band */
    thin_app_show(app, SCREEN_LOGIN);
    settle_ui(app->window);
    if (app->login_status && GTK_IS_MENU_BUTTON(app->login_status)) {
      GtkPopover *pop =
          gtk_menu_button_get_popover(GTK_MENU_BUTTON(app->login_status));
      if (pop) {
        gtk_popover_popup(pop);
        settle_ui(app->window);
      }
    }
    take_shot(app, "qs-panel");
  } else if (walk_step == WALK_POWER_POP) {
    /* Power pill menu — session chrome, not VDI host power */
    app->allow_shutdown = true;
    app->allow_reboot = true;
    thin_app_show(app, SCREEN_LOGIN);
    settle_ui(app->window);
    if (app->login_power)
      thin_show_power_menu(app, SCREEN_LOGIN, app->login_power);
    settle_ui(app->window);
    take_shot(app, "power-popover");
  }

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
  /* walk-states: 1920x1080 matches Penpot baseline canvas; normal boot fullscreen */
  if (app->walk_states) {
    gtk_window_set_default_size(GTK_WINDOW(app->window), 1920, 1080);
    gtk_window_resize(GTK_WINDOW(app->window), 1920, 1080);
  } else {
    gtk_window_fullscreen(GTK_WINDOW(app->window));
  }
  thin_build_screens(app);
  thin_build_session_bar(app);
  gtk_container_add(GTK_CONTAINER(app->window), app->stack);
  thin_apply_power_visibility(app);
  if (app->ui_source && strcmp(app->ui_source, "server") != 0 &&
      app->login_builtin_note && !app->walk_states) {
    gtk_label_set_text(GTK_LABEL(app->login_builtin_note),
                       "当前使用内置界面");
    gtk_widget_show(app->login_builtin_note);
  }

  gtk_widget_show_all(app->window);
  thin_app_show(app, SCREEN_SPLASH);

  if (app->walk_states) {
    walk_step = 0;
    g_timeout_add(700, walk_next, app);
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
