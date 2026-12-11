/* ThinOS GTK3 kiosk GUI — shared application state */
#ifndef THINOS_GUI_APP_H
#define THINOS_GUI_APP_H

#include <gtk/gtk.h>
#include <stdbool.h>
#ifdef HAVE_X11
#include <X11/Xlib.h>
#else
typedef void Display;
#endif

#define UI_FORMAT_CURRENT 1
#define SILENCE_WATCHDOG_SEC 60
#define START_ABSOLUTE_SEC (10 * 60)
#define EDGE_HIDE_MS 3000
#define ADMIN_CLICK_WINDOW_MS 3000
#define ADMIN_CLICK_NEED 5
#define AUTH_FAIL_CONTACT_AFTER 3

typedef enum {
  SCREEN_SPLASH = 0,
  SCREEN_LOGIN,
  SCREEN_CONNECTING,
  SCREEN_VM_SELECT,
  SCREEN_ERROR,
  SCREEN_LOCK,
  SCREEN_ADMIN,
  SCREEN_COUNT
} ThinScreen;

typedef struct {
  GtkApplication *gapp;
  GtkWidget *window;
  GtkWidget *stack;

  /* named screens */
  GtkWidget *splash;
  GtkWidget *login;
  GtkWidget *connecting;
  GtkWidget *vm_select;
  GtkWidget *error;
  GtkWidget *lock;
  GtkWidget *admin;

  /* login widgets */
  GtkWidget *login_title;
  GtkWidget *login_user;
  GtkWidget *login_pass;
  GtkWidget *login_hint;
  GtkWidget *login_btn;
  GtkWidget *login_power;
  GtkWidget *login_logo;
  GtkWidget *login_builtin_note;
  GtkWidget *login_status;

  /* connecting */
  GtkWidget *conn_label;
  GtkWidget *conn_hint;
  GtkWidget *conn_spinner;
  GtkWidget *conn_cancel;

  /* vm select */
  GtkWidget *vm_flow;

  /* error */
  GtkWidget *err_title;
  GtkWidget *err_body;
  GtkWidget *err_contact;
  GtkWidget *err_log;
  GtkWidget *err_log_sw;
  GtkWidget *err_log_toggle;
  GtkWidget *err_retry;

  /* lock */
  GtkWidget *lock_clock;
  GtkWidget *lock_pass;
  GtkWidget *lock_hint;
  GtkWidget *lock_unlock;
  GtkWidget *lock_power;
  GtkWidget *lock_status;
  bool lock_is_cover; /* auto.login: any-key unlock */

  /* Session overlay bar is not created. Pointers stay so callers compile. */
  GtkWidget *session_bar;
  GtkWidget *bar_vol;
  GtkWidget *bar_net;
  GtkWidget *bar_clock;
  guint bar_hide_source;
  bool bar_visible;
  bool session_active;

  /* admin sidebar + stack — filled in admin.c */
  GtkWidget *admin_sidebar;
  GtkWidget *admin_stack;

  /* config / runtime */
  char *support_contact;
  char *ravada_url;
  char *default_profile;
  char *admin_password_hash;
  char *ui_source;
  bool allow_shutdown;
  bool allow_reboot;
  int idle_minutes;
  int reconnect_tries;
  int reconnect_delay_sec;
  int ui_format_loaded;

  /* session credentials (cleared on return to login) */
  char *session_user;
  char *session_pass;
  bool from_auto_login;
  int auth_fail_count;
  bool reconnecting;

  /* connect child */
  GPid connect_pid;
  int connect_stdout;
  int connect_proto; /* fd for PHASE/RESULT */
  GIOChannel *proto_chan;
  guint proto_watch;
  guint silence_watch;
  guint start_deadline_watch;
  gint64 last_phase_ms;
  bool in_start_phase;
  GString *proto_buf;
  GString *stdout_buf;
  char *pending_vv;
  char *selected_machine;

  /* viewer */
  GPid viewer_pid;
  guint viewer_watch;

  /* idle */
  guint idle_timer;
  Display *xdisplay;

  /* walk-states */
  bool walk_states;
  char *screenshot_dir;
  guint walk_source;

  /* power dialog parent screen */
  ThinScreen power_return;
} ThinApp;

ThinApp *thin_app_get(void);
void thin_app_show(ThinApp *app, ThinScreen s);
void thin_clear_credentials(ThinApp *app);
void thin_secure_free(char **p);
char *thin_cfg_get(const char *key, const char *def);
bool thin_cfg_get_bool(const char *key, bool def);
int thin_cfg_get_int(const char *key, int def);
void thin_load_config(ThinApp *app);
void thin_apply_power_visibility(ThinApp *app);
const char *thin_ui_dir(void);
bool thin_load_css(void);
char *thin_read_file(const char *path);
void thin_set_login_hint(ThinApp *app, const char *msg, bool show_contact);
void thin_begin_connect(ThinApp *app, const char *user, const char *pass,
                        const char *machine, bool reconnect);
void thin_cancel_connect(ThinApp *app);
void thin_start_session(ThinApp *app, const char *vv_path);
void thin_stop_session(ThinApp *app, bool user_exit);
void thin_show_error(ThinApp *app, const char *title, const char *body);
void thin_show_power_dialog(ThinApp *app, ThinScreen return_to);
void thin_build_screens(ThinApp *app);
void thin_build_session_bar(ThinApp *app);
void thin_session_bar_set_active(ThinApp *app, bool on);
void thin_admin_fill(ThinApp *app);
bool thin_verify_admin_password(ThinApp *app, const char *pass);
void thin_populate_vm_grid(ThinApp *app, const char *list_text);
void thin_update_clocks(ThinApp *app);
void thin_arm_idle(ThinApp *app);
void thin_disarm_idle(ThinApp *app);
unsigned long thin_xss_idle_ms(ThinApp *app);
bool thin_state_is_persistent(void);
void thin_banner_persist_hint(GtkWidget *parent);

#endif
