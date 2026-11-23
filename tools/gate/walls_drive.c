/* tools/gate/walls_drive.c — the RUSH_SELFTEST=walls reference ( P7), as a command-line tool. Dev / gate tool, not part of the app.
 *
 * Headless app core (Rush2049-Mac gcb.c + libgamecore_app.a), the same flow as SelfTest.walls(): gcb_init, gcb_resources_init(<Resources>), then per
 * venue the game's own start (gcb_boot_quickstart, car 0: the menus driven by pad presses up to the first race frame), A held, 900 race
 * ticks (one VI field each; stunt1: stick +50 from tick 200); prints the player car every EVERY ticks (default 20) and at 880.
 * The boot is exclusive per process: ONLY=<venue> runs one venue; without it each of the five venues runs in a child process of this tool.
 * (The ROM= / NOOP= / CAPDIR= modes of the older tool, which replaced production ports by the original ROM code run in mipsi on the emulated
 * memory, are gone: there is no emulated memory to run it on. The ROM-vs-native check of a function is the diffcheck harness.)
 * Build + run: tools/gate/walls_drive.sh. */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

static const char *v[5] = { "battle1", "battle4", "obstacle1", "stunt1", "track2" };
static const int vidx[5] = { 6, 9, 18, 14, 1 };
static const int after[5] = { 0, 0, 0, 200, 0 }, sx[5] = { 0, 0, 0, 50, 0 };

static int run_venue(const char *res, int k, int every)
{
    if (gd_open(res, vidx[k], 0) != 0) { printf("%s: start failed\n", v[k]); return 2; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { printf("%s: no race frame within 3000 fields\n", v[k]); return 2; }
    int pc = gcb_player_car();
    long f0 = gcb_fault_count();
    for (int t = 0; t < 900; t++) {
        gcb_set_pad(0, 0x8000, (int8_t)(t >= after[k] ? sx[k] : 0), 0);
        gd_tick(1);
        GcbCar c; gcb_car(pc, &c);
        if ((every > 0 && t % every == 0) || t == 880)
            printf("%-9s t=%4d pos %10.4f %9.4f %10.4f v %8.3f faults %ld\n", v[k], t, c.pos[0], c.pos[1], c.pos[2], c.speed, gcb_fault_count() - f0);
    }
    printf("faults %ld last: %s\n", gcb_fault_count(), gcb_last_fault());
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv)
{
    const char *res = argc > 1 ? argv[1] : "Rush2049-Mac/Resources";
    const char *only = getenv("ONLY");
    int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 20;
    int rc = 0;
    printf("resources %s\n", res);
    fflush(stdout);
    for (int k = 0; k < 5; k++) {
        if (only && strcmp(only, v[k])) continue;
        pid_t p = fork();
        if (p == 0) _exit(run_venue(res, k, every));
        int st = 0; waitpid(p, &st, 0);
        if (!WIFEXITED(st) || WEXITSTATUS(st)) rc = 1;
    }
    return rc;
}
