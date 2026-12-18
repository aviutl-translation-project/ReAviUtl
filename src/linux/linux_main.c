#include <windows.h>
#include <stdio.h>
#include <string.h>

extern int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdline, int show);

int main(int argc, char **argv) {
    pawin32_init(argc, argv);
    static char cmdline[4096];
    size_t pos = 0;
    for (int i = 1; i < argc && pos + 4 < sizeof(cmdline); i++) {
        if (i > 1) cmdline[pos++] = ' ';
        int need_q = strchr(argv[i], ' ') != NULL;
        if (need_q) cmdline[pos++] = '"';
        pos += (size_t)snprintf(cmdline + pos, sizeof(cmdline) - pos, "%s", argv[i]);
        if (need_q && pos + 2 < sizeof(cmdline)) cmdline[pos++] = '"';
    }
    cmdline[pos] = '\0';
    int rc = WinMain(GetModuleHandleA(NULL), NULL, cmdline, SW_SHOWDEFAULT);
    pawin32_shutdown();
    return rc;
}
