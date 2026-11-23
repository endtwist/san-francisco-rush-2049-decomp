/* tools/gate/standalone_app.c — the app's start of a venue as a command-line tool: same library (libgamecore_app.a) and the same GameCoreBridge
 * code the app runs. The game boots from its own code and its menus are driven by pad presses (gcb_boot_quickstart) up to the first race frame.
 *
 * usage: standalone_app --resources DIR --venue V [--car C] [--max N]
 *        standalone_app --list-ports FILE   the app's dispatch table, then exit
 *   --max N   give up after N VI fields without a race frame (default 3000)
 * Prints one SA line (ok, fields, frames, state, stubs). Development / gate tool.
 * (The RDRAM dump, SELECT TRACK pokes, per-player cars and path override of the older tool are gone: the game state is native, there is no memory image
 * to write or dump; the app's start is one venue and one car.) */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *res = getenv("RUSH_RESOURCES");
    int venue = -1, car = 0, max_fields = 3000;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--list-ports") && i + 1 < argc) {   /* the app's dispatch table, then exit */
            int n = gcb_list_ports(argv[++i]);
            printf("LISTPORTS app rows=%d file=%s\n", n, argv[i]);
            fflush(stdout);
            _exit(n < 0);
        }
        else if (!strcmp(argv[i], "--resources") && i + 1 < argc) res = argv[++i];
        else if (!strcmp(argv[i], "--venue") && i + 1 < argc) venue = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--car") && i + 1 < argc) car = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--max") && i + 1 < argc) max_fields = atoi(argv[++i]);
        else { fprintf(stderr, "standalone_app: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!res) { fprintf(stderr, "standalone_app: --resources DIR\n"); return 2; }
    if (venue < 0) { fprintf(stderr, "standalone_app: --venue V\n"); return 2; }
    int rc = gd_open(res, venue, car);
    int fields = rc == 0 ? gd_run_until_state(GD_STATE_RACE_FRAME, max_fields) : -1;
    GcbBootInfo bi; gcb_boot_info(&bi);
    printf("SA ok=%d rc=%d field=%u frames=%u state=0x%08X stubs=%d", fields >= 0, rc, bi.field, bi.frames, bi.state, bi.stubs);
    for (int i = 0; i < bi.stubs && i < 8; i++) printf(" 0x%08X", bi.stub_addr[i]);
    printf("\n");
    fflush(stdout);
    _exit(fields >= 0 ? 0 : 1);
}
