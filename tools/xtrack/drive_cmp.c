/* tools/xtrack/drive_cmp.c — functional test of a converted road resource.
 * Dev tool, not part of the app; extra-track lane ("xtrack").
 *
 * Headless app core (Rush2049-Mac gcb.c + libgamecore_app.a), the game's own start for a venue (gcb_boot_quickstart: the menus driven by pad
 * presses up to the first race frame, car 0), AI on, the player at full throttle (optional stick), N race ticks (one VI field each). Per
 * variant (one boot per process: the variants run one after another in a child process of this tool each, --variant K runs the K-th):
 *   real           the venue's own road resource, untouched
 *   <file.bin>     that road resource replaces the venue's at the first race frame (gcb_road_swap: the tables are re-pointed as the game's
 *                  road loader does; mover count = the file's count[4])
 * In every variant (real included) each car's ground caches are cleared at tick 0 (gcb_road_clear_caches), so the variants start from identical
 * state apart from the resource.
 * Prints every car every EVERY ticks: "var t car x y z speed player raceDist lap".
 *
 *   drive_cmp RESOURCES VENUE TICKS STEER variant...
 */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#define NCARS 8

static int run_variant(const char *res, int venue, int ticks, int steer, int every, const char *var)
{
    const char *vtag = strrchr(var, '/') ? strrchr(var, '/') + 1 : var;
    uint16_t c6[6];
    if (gd_open(res, venue, 0) != 0) { printf("# %s: start failed\n", var); return 2; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { printf("# %s: no race frame within 3000 fields\n", var); return 2; }
    if (gcb_road_header(c6)) printf("# %s: original road header segs %u polys %u movers %u\n", var, c6[0], c6[2], c6[4]);
    if (strcmp(var, "real")) {
        FILE *f = fopen(var, "rb");
        if (!f) { printf("# cannot open %s\n", var); return 2; }
        static uint8_t buf[4u << 20]; long n = (long)fread(buf, 1, sizeof buf, f); fclose(f);
        if (gcb_road_swap(buf, (size_t)n) != 0) { printf("# %s: road block shorter than its header names\n", var); return 2; }
        printf("# %s: road swapped (%ld bytes)\n", var, n);
    }
    gcb_road_clear_caches();
    int pc = gcb_player_car();
    long f0 = gcb_fault_count();
    for (int t = 0; t <= ticks; t++) {
        if (t % every == 0)
            for (int i = 0; i < NCARS; i++) {
                GcbCar c; gcb_car(i, &c);
                if (c.kind != 1 && c.kind != 2) continue;
                printf("%s %d %d %.4f %.4f %.4f %.3f %d %.2f %d\n", vtag, t, i, c.pos[0], c.pos[1], c.pos[2], c.speed, i == pc, c.raceDist, c.lap);
            }
        if (t == ticks) break;
        gcb_set_pad(0, 0x8000, (int8_t)steer, 0);
        gd_tick(1);
    }
    printf("# %s: faults %ld last: %s\n", var, gcb_fault_count() - f0, gcb_last_fault());
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: drive_cmp RESOURCES VENUE TICKS STEER variant...\n"); return 2; }
    const char *res = argv[1];
    int venue = atoi(argv[2]), ticks = atoi(argv[3]), steer = atoi(argv[4]);
    int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 20;
    int rc = 0;
    printf("# resources %s\n", res);
    fflush(stdout);
    for (int v = 5; v < argc; v++) {
        pid_t p = fork();   /* the boot is exclusive per process */
        if (p == 0) _exit(run_variant(res, venue, ticks, steer, every, argv[v]));
        int st = 0; waitpid(p, &st, 0);
        if (!WIFEXITED(st) || WEXITSTATUS(st)) rc = 1;
    }
    return rc;
}
