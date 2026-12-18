#include <windows.h>
#include "plugin_bridge.h"

BOOL plugin_bridge_is_active(void) { return FALSE; }
BOOL plugin_bridge_load_dir(const char *d, HWND h, EDITP *e) { (void)d;(void)h;(void)e; return FALSE; }
BOOL plugin_bridge_load_file(const char *f, HWND h, EDITP *e) { (void)f;(void)h;(void)e; return FALSE; }
void plugin_bridge_shutdown(void) {}
int plugin_bridge_get_filter_count(void) { return 0; }
const char *plugin_bridge_get_filter_name(int i) { (void)i; return NULL; }
int plugin_bridge_get_filter_flags(int i) { (void)i; return 0; }
HWND plugin_bridge_get_filter_hwnd(int i) { (void)i; return NULL; }
BOOL plugin_bridge_get_filter_has_proc(int i) { (void)i; return FALSE; }
int plugin_bridge_get_filter_priority(int i) { (void)i; return 64; }
BOOL plugin_bridge_set_filter_priority(int i, int p, BOOL s) { (void)i;(void)p;(void)s; return FALSE; }
BOOL plugin_bridge_invalidate_caches(void) { return FALSE; }
int plugin_bridge_get_menu_item_count(void) { return 0; }
BOOL plugin_bridge_get_menu_item(int i, BridgeMenuItemInfo *o) { (void)i;(void)o; return FALSE; }
BOOL plugin_bridge_show_window(int i, int m) { (void)i;(void)m; return FALSE; }
BOOL plugin_bridge_exec_menu_item(int i) { (void)i; return FALSE; }
BOOL plugin_bridge_send_filter_command(int i, int c) { (void)i;(void)c; return FALSE; }
BOOL plugin_bridge_import_exo(int i, const char *p, EDITP *e) { (void)i;(void)p;(void)e; return FALSE; }
BOOL plugin_bridge_forward_mouse(UINT m, WPARAM w, int x, int y) { (void)m;(void)w;(void)x;(void)y; return FALSE; }
BOOL plugin_bridge_forward_key(UINT v, BOOL d, LPARAM l) { (void)v;(void)d;(void)l; return FALSE; }
BOOL plugin_bridge_open_video(const char *f, EDITP *e) { (void)f;(void)e; return FALSE; }
BOOL plugin_bridge_open_audio(const char *f, EDITP *e) { (void)f;(void)e; return FALSE; }
BOOL plugin_bridge_close_video(EDITP *e) { (void)e; return FALSE; }
BOOL plugin_bridge_load_aup(const char *p, EDITP *e) { (void)p;(void)e; return FALSE; }
BOOL plugin_bridge_save_aup(const char *p, EDITP *e) { (void)p;(void)e; return FALSE; }
BOOL plugin_bridge_sync_to_bridge(EDITP *e) { (void)e; return FALSE; }
BOOL plugin_bridge_sync_from_bridge(EDITP *e) { (void)e; return FALSE; }
BOOL plugin_bridge_render_frame(EDITP *e, int n, BOOL p) { (void)e;(void)n;(void)p; return FALSE; }
BOOL plugin_bridge_render_frame_subset(EDITP *e, int n, BOOL p, const int *f, int c) { (void)e;(void)n;(void)p;(void)f;(void)c; return FALSE; }
int plugin_bridge_render_audio(EDITP *e, int n, short *b, int s, int c) { (void)e;(void)n;(void)b;(void)c; return s; }
int plugin_bridge_render_audio_subset(EDITP *e, int n, short *b, int s, int c, const int *f, int fc) { (void)e;(void)n;(void)b;(void)c;(void)f;(void)fc; return s; }
BOOL plugin_bridge_debug_cmd(const char *c) { (void)c; return FALSE; }
BOOL plugin_bridge_notify_save_start(EDITP *e, int s, int end_f, int fl) { (void)e;(void)s;(void)end_f;(void)fl; return FALSE; }
BOOL plugin_bridge_notify_save_end(EDITP *e, int fl) { (void)e;(void)fl; return FALSE; }
BOOL plugin_bridge_scan_auo(const char *d, HWND h, EDITP *e) { (void)d;(void)h;(void)e; return FALSE; }
BOOL plugin_bridge_load_auo(const char *p, HWND h, EDITP *e) { (void)p;(void)h;(void)e; return FALSE; }
int plugin_bridge_get_auo_count(void) { return 0; }
BOOL plugin_bridge_get_auo_info(int i, BridgeAuoInfo *o) { (void)i;(void)o; return FALSE; }
BOOL plugin_bridge_auo_output(int i, const char *p, int fl, EDITP *e, HWND o, BridgeEncodeProgressFn cb, void *u) { (void)i;(void)p;(void)fl;(void)e;(void)o;(void)cb;(void)u; return FALSE; }
BOOL plugin_bridge_auo_config(int i, HWND o) { (void)i;(void)o; return FALSE; }
void plugin_bridge_request_encode_abort(void) {}
const char *plugin_bridge_get_filter_info(int index) { (void)index; return ""; }
const char *plugin_bridge_get_filter_path(int index) { (void)index; return ""; }
BOOL plugin_bridge_set_filter_active(int index, int mode) { (void)index;(void)mode; return FALSE; }
BOOL plugin_bridge_filter_io(int index, BOOL is_export, EDITP *ep) { (void)index;(void)is_export;(void)ep; return FALSE; }
BOOL plugin_bridge_scan_input_color(const char *plugin_dir, HWND main_hwnd) { (void)plugin_dir;(void)main_hwnd; return FALSE; }
int plugin_bridge_get_aui_count(void) { return 0; }
BOOL plugin_bridge_get_aui_info(int idx, BridgeAuiInfo *out_info) { (void)idx;(void)out_info; return FALSE; }
BOOL plugin_bridge_aui_config(int idx, HWND owner) { (void)idx;(void)owner; return FALSE; }
BOOL plugin_bridge_aui_set_priority(int idx, int priority) { (void)idx;(void)priority; return FALSE; }
int plugin_bridge_aui_open(int idx, const char *filepath, int open_flag, BridgeAuiOpenInfo *out_info) { (void)idx;(void)filepath;(void)open_flag;(void)out_info; return -1; }
BOOL plugin_bridge_aui_close(int handle_slot) { (void)handle_slot; return FALSE; }
BOOL plugin_bridge_aui_read_video(int handle_slot, int frame_num, PIXEL_YC *ycp, int yc_stride, int w, int h) { (void)handle_slot;(void)frame_num;(void)ycp;(void)yc_stride;(void)w;(void)h; return FALSE; }
int plugin_bridge_aui_read_audio(int handle_slot, int sample_num, short *buf, int samples, int req_rate, int req_ch) { (void)handle_slot;(void)sample_num;(void)buf;(void)samples;(void)req_rate;(void)req_ch; return 0; }
BOOL plugin_bridge_aui_is_keyframe(int handle_slot, int frame_num) { (void)handle_slot;(void)frame_num; return TRUE; }
int plugin_bridge_get_auc_count(void) { return 0; }
BOOL plugin_bridge_get_auc_info(int idx, BridgeAucInfo *out_info) { (void)idx;(void)out_info; return FALSE; }
