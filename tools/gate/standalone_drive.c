/* tools/gate/standalone_drive.c — DEVELOPMENT / validation tool: the app's venue start (gcb_boot_quickstart: the game's menus driven by pad presses
 * up to the first race frame; same library + GameCoreBridge as the app) then N race ticks (one VI field each) with A held from tick --gas-from,
 * printing every 2nd tick the game state and the player car's velocity / position (typed accessors: gcb_game_state, gcb_car) in the layout of the
 * emulator's PEEK lines (tools/gate/emu/capture_venue.py --drive: state, vx vy vz, px py pz), so that the first seconds after the first race frame
 * can be compared with the ROM.
 * usage: standalone_drive --resources DIR --venue V [--car C] [--ticks N] [--gas-from T] */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *res = getenv("RUSH_RESOURCES");
    int venue = 0, car = 0, ticks = 700, gas = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) res = argv[++i];
        else if (!strcmp(argv[i], "--venue") && i + 1 < argc) venue = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--car") && i + 1 < argc) car = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ticks") && i + 1 < argc) ticks = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--gas-from") && i + 1 < argc) gas = atoi(argv[++i]);
        else { fprintf(stderr, "standalone_drive: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!res) { fprintf(stderr, "standalone_drive: --resources DIR\n"); return 2; }
    if (gd_open(res, venue, car) != 0) { printf("start failed\n"); return 1; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { printf("no race frame within 3000 fields\n"); return 1; }
    int pc = gcb_player_car();
    for (int t = 0; t < ticks; t++) {
        if (t % 2 == 0) {
            GcbCar c; gcb_car(pc, &c);
            printf("TICK %4d state=0x%08X vel %.4f %.4f %.4f pos %.4f %.4f %.4f\n", t, gcb_game_state(), c.vel[0], c.vel[1], c.vel[2], c.pos[0], c.pos[1], c.pos[2]);
        }
        gcb_set_pad(0, t >= gas ? 0x8000 : 0, 0, 0);
        gd_tick(1);
    }
    printf("faults %ld\n", gcb_fault_count());
    fflush(stdout);
    _exit(0);
}
