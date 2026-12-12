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
  GtkWidget *login_fail_banner;
  GtkWidget *login_fail_box;
  GtkWidget *login_btn;
  GtkWidget *login_power;
  GtkWidget *login_logo;
  GtkWidget *login_builtin_note;
  GtkWidget *login_status;
  GtkWidget *login_card;

  /* splash */
  GtkWidget *splash_progress;
  GtkWidget *splash_orb;

  /* connecting */
  GtkWidget *conn_label;
  GtkWidget *conn_hint;
  GtkWidget *conn_spinner;
  GtkWidget *conn_cancel;

  /* vm select */
  GtkWidget *vm_flow;
  GtkWidget *vm_window;
  GtkWidget *vm_status;

  /* error */
  GtkWidget *err_icon;
  GtkWidget *err_title;
  GtkWidget *err_body;
  GtkWidget *err_contact;
  GtkWidget *err_log;
  GtkWidget *err_log_sw;
  GtkWidget *err_log_toggle;
  GtkWidget *err_retry;
  GtkWidget *err_status;
  GtkWidget *err_card;

  /* lock */
  GtkWidget *lock_clock;
  GtkWidget *lock_date;
  GtkWidget *lock_user_label;
  GtkWidget *lock_pass;
  GtkWidget *lock_hint;
  GtkWidget *lock_unlock;
  GtkWidget *lock_power;
  GtkWidget *lock_status;
  bool lock_is_cover; /* auto.login: any-key unlock */

  /* admin shell */
  GtkWidget *admin_window;
  GtkWidget *admin_host;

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
  GIOChannel *stdout_chan;
  guint proto_watch;
  guint stdout_watch;
  guint child_watch;
  guint silence_watch;
  guint start_deadline_watch;
  gint64 last_phase_ms;
  bool in_start_phase;
  bool connect_result_done;
  bool connect_cancelled;
  GString *proto_buf;
  GString *stdout_buf;
  char *pending_vv;
  char *selected_machine;

  /* viewer */
  GPid viewer_pid;
  guint viewer_watch;
  guint reconnect_timer;

  /* idle */
  guint idle_timer;
  Display *xdisplay;

  /* walk-states */
  bool walk_states;
  char *screenshot_dir;
  guint walk_source;

  /* power / admin return screens */
  ThinScreen power_return;
  ThinScreen admin_return;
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
void thin_show_power_menu(ThinApp *app, ThinScreen return_to, GtkWidget *anchor);
void thin_set_login_fail(ThinApp *app, bool failed);
void thin_build_screens(ThinApp *app);
GtkWidget *thin_make_status_band(ThinApp *app, bool error_net);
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

/* Live host metrics (status band / QS / 性能页) */
typedef struct {
  int cpu_pct;     /* 0–100, -1 unknown */
  int mem_pct;     /* 0–100 */
  int bat_pct;     /* 0–100, -1 if no battery */
  int vol_pct;     /* 0–100, -1 unknown */
  int bt_count;    /* paired/connected estimate */
  int net_ms;      /* RTT ms; -1 disconnected / unknown */
  int net_mbps;    /* approximate RX+TX Mbps; -1 unknown */
  char mode[16];   /* e.g. 平衡 */
} ThinHostMetrics;

void thin_sample_host_metrics(ThinHostMetrics *m);
void thin_refresh_status_metrics(ThinApp *app);
void thin_osk_set_active(gboolean on);

/* Admin: open page after optional password gate (from QS tiles) */
void thin_admin_open_page(ThinApp *app, const char *page);

/* Entry format helpers for settings forms */
bool thin_valid_ipv4(const char *s);
bool thin_valid_url(const char *s);
bool thin_valid_hex4(const char *s);
bool thin_valid_disk_name(const char *s);
bool thin_valid_hostname(const char *s);
void thin_entry_filter_ipv4(GtkEntry *e);
void thin_entry_filter_hex(GtkEntry *e, int max_len);
void thin_entry_filter_digits(GtkEntry *e, int max_len);
void thin_entry_filter_disk(GtkEntry *e);

#endif
