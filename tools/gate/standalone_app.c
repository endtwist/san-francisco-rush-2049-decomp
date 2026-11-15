/* tools/gate/standalone_app.c — the app's standalone start (gcb.c
 * gcb_standalone_run / gcb_standalone_start) as a command-line tool (docs/075):
 * same library (Rush2049-Mac/.gamecore/libgamecore_app.a) and the same
 * GameCoreBridge code the app runs.
 *
 * usage: standalone_app --resources DIR (--venue V [--car C] | --menu FILE) [--stop grid|menu]
 *                       [--delay N] [--fork] [--dump FILE] [--max N]
 *        standalone_app --list-ports FILE   the app's dispatch table (docs/126), then exit
 *   --menu FILE  extra "ADDR SIZE VALUE" writes at SELECT TRACK (development)
 *   --path race|stunt|battle  override the SELECT MODE path of gcb_standalone_venue
 *   --cars C0,C1,C2,C3  per-player cars (default: --car for every player); the emulator's
 *                battle runs leave player 2 on the car-select start cursor, car 2 (docs/077)
 * Prints one SA line (ok, fields, state, stubs). Development / gate tool. */
#include "gcb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
extern unsigned char *gc_rdram;

int main(int argc, char **argv)
{
    int cars[4] = { -1, -1, -1, -1 };
    const char *res = getenv("RUSH_RESOURCES"), *menu = NULL, *dump = NULL;
    int venue = -1, car = 0, fk = 0, path = -1;
    GcbStandaloneReq rq; memset(&rq, 0, sizeof rq); rq.stop = GCB_SA_GRID;
    static GcbPoke pk[65536]; int np = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--list-ports") && i + 1 < argc) {   /* docs/126: the app's dispatch table, then exit */
            int n = gcb_list_ports(argv[++i]);
            printf("LISTPORTS app rows=%d file=%s\n", n, argv[i]);
            fflush(stdout);
            _exit(n < 0);
        }
        else if (!strcmp(argv[i], "--resources") && i + 1 < argc) res = argv[++i];
        else if (!strcmp(argv[i], "--venue") && i + 1 < argc) venue = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--car") && i + 1 < argc) car = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--menu") && i + 1 < argc) menu = argv[++i];
        else if (!strcmp(argv[i], "--stop") && i + 1 < argc) { i++; rq.stop = !strcmp(argv[i], "menu") ? GCB_SA_MAINMENU : GCB_SA_GRID; }
        else if (!strcmp(argv[i], "--delay") && i + 1 < argc) rq.grid_delay = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--max") && i + 1 < argc) rq.max_fields = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc) dump = argv[++i];
        else if (!strcmp(argv[i], "--fork")) fk = 1;
        else if (!strcmp(argv[i], "--cars") && i + 1 < argc) { char *q = argv[++i]; for (int k = 0; k < 4 && *q; k++) { cars[k] = (int)strtol(q, &q, 10); if (*q == ',') q++; } }
        else if (!strcmp(argv[i], "--path") && i + 1 < argc) { i++; path = !strcmp(argv[i], "stunt") ? 1 : !strcmp(argv[i], "battle") ? 2 : 0; }
        else { fprintf(stderr, "standalone_app: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!res) { fprintf(stderr, "standalone_app: --resources DIR\n"); return 2; }
    if (menu) {
        FILE *f = fopen(menu, "r"); char l[256];
        if (!f) { perror(menu); return 2; }
        while (fgets(l, sizeof l, f) && np < 65536) {
            char *h = strchr(l, '#'); if (h) *h = 0;
            unsigned a, v; int s;
            if (sscanf(l, "%x %d %x", &a, &s, &v) == 3) pk[np++] = (GcbPoke){ a, (uint32_t)s, v };
        }
        fclose(f);
    }
    if (venue >= 0) { int st = rq.stop, gd = rq.grid_delay, mx = rq.max_fields; gcb_standalone_venue(venue, car, &rq); rq.stop = st; rq.grid_delay = gd; rq.max_fields = mx; }
    if (path >= 0) rq.path = path;
    for (int k = 0; k < 4; k++) if (cars[k] >= 0) rq.car[k] = cars[k];
    rq.pokes = pk; rq.npokes = np;
    GcbStandaloneInfo in;
    int rc = fk ? gcb_standalone_start(res, &rq, &in) : gcb_standalone_run(res, &rq, &in);
    printf("SA ok=%d rc=%d inject_field=%u grid_field=%u field=%u frames=%u state=0x%08X stubs=%d", in.ok, rc,
           in.inject_field, in.grid_field, in.field, in.frames, in.state, in.stubs);
    for (int i = 0; i < in.stubs && i < 16; i++) printf(" 0x%08X", in.stub_addr[i]);
    printf("%s%s\n", in.error[0] ? " error=" : "", in.error);
    if (rc == 0 && dump) {
        FILE *d = fopen(dump, "wb");
        if (d) { fwrite(gc_rdram, 1, 8u << 20, d); fclose(d); printf("DUMP %s\n", dump); }
    }
    fflush(stdout);
    _exit(rc == 0 ? 0 : 1);
}
