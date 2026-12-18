#include "darken_theme.h"

void darken_theme_on_aul_detected(const char *aul_path) { (void)aul_path; }
void darken_theme_shutdown(void) {}
BOOL darken_theme_is_active(void) { return FALSE; }
void darken_theme_hook_module(HMODULE mod) { (void)mod; }
void darken_theme_apply_window(HWND hwnd) { (void)hwnd; }
HICON darken_theme_recolor_icon(HICON icon, const char *icon_name) { (void)icon_name; return icon; }
