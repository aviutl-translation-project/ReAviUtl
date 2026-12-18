#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <signal.h>
#include <execinfo.h>
#include "debug_console.h"

static volatile LONG g_exfunc_trace = 0;
static BOOL g_visible = TRUE;

static void sig_crash_handler(int sig) {
    void *bt[48];
    int n = backtrace(bt, 48);
    fprintf(stderr, "\n[reaviutl64] FATAL SIGNAL %d\n", sig);
    backtrace_symbols_fd(bt, n, 2);
    _exit(128 + sig);
}

void debug_console_init(BOOL is_bridge_helper) {
    (void)is_bridge_helper;
    signal(SIGSEGV, sig_crash_handler);
    signal(SIGABRT, sig_crash_handler);
    signal(SIGBUS, sig_crash_handler);
    signal(SIGFPE, sig_crash_handler);
    signal(SIGPIPE, SIG_IGN);
}
void debug_console_start_input(HWND notify_hwnd) { (void)notify_hwnd; }
BOOL debug_console_pop_command(char *out_buf, int max_len) { (void)out_buf; (void)max_len; return FALSE; }
void debug_console_shutdown(void) {}
BOOL debug_console_is_visible(void) { return g_visible; }
void debug_console_set_visible(BOOL visible) { g_visible = visible; }
BOOL debug_console_toggle_visible(void) { g_visible = !g_visible; return g_visible; }
void debug_console_clear(void) {}
void debug_console_set_exfunc_trace(BOOL enable) { g_exfunc_trace = enable ? 1 : 0; }
BOOL debug_console_get_exfunc_trace(void) { return g_exfunc_trace != 0; }
int debug_console_seh_filter(EXCEPTION_POINTERS *ep, const char *plugin_name, const char *stage) {
    (void)ep; (void)plugin_name; (void)stage;
    return EXCEPTION_EXECUTE_HANDLER;
}

void dbg_log_level(int level, const char *tag, const char *fmt, ...) {
    char msg[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    const char *col = "";
    const char *rst = "\033[0m";
    if (level == DBG_LEVEL_ERROR) col = "\033[31m";
    else if (level == DBG_LEVEL_WARN) col = "\033[33m";
    else if (level == DBG_LEVEL_PLUGIN) col = "\033[36m";
    else if (level == DBG_LEVEL_AUP) col = "\033[35m";
    else rst = "";
    if (tag) fprintf(stderr, "%s[%s] %s%s\n", col, tag, msg, rst);
    else fprintf(stderr, "%s%s%s\n", col, msg, rst);
    fflush(stderr);
}
