/* tools/gate/crash_drive.c — DEVELOPMENT tool: a wreck pad script on the game's own start (gcb_boot_quickstart: the menus driven by pad presses
 * up to the race load of the venue, car 0), as RUSH_SELFTEST=crash runs it: A (gas) from tick 0, stick x SX from tick STEER (wall scenario: 80 from
 * 400, the emulator program of tools/gate/crash_capture.py 'wall'), N race ticks (one VI field each, counted from the first race frame).
 * Prints every tick where the player car's wreck chain (gcb_car_wreck: crash byte, wreck state, respawn event, respawn counter, selector)
 * changes, with the position, and the live frames.
 * --drop T --nogas: the 'drop' scenario (lift the player car 600 ft at tick T, no input; the car is placed with its velocities zeroed).
 * --shots DIR: the live frames 25 and 55 ticks after the crash (the emulator screenshots of references/race-rules.md are crash + 25 / + 55
 * polls) are written as DIR/c25/frame.rdlf, DIR/c55/frame.rdlf (packed HLE frames for tools/render/rhle_render).
 * usage: crash_drive --resources DIR [--venue V] [--steer T] [--sx X] [--ticks N] [--drop T] [--nogas] [--shots DIR] */
#include "gcb_drive.h"
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char **argv)
{
    const char *res = getenv("RUSH_RESOURCES");
    int venue = 0, steer = 400, sx = 80, ticks = 1400, drop = -1, gas = 1; const char *shots = NULL; int crash_t = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) res = argv[++i];
        else if (!strcmp(argv[i], "--venue") && i + 1 < argc) venue = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--steer") && i + 1 < argc) steer = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sx") && i + 1 < argc) sx = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ticks") && i + 1 < argc) ticks = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--drop") && i + 1 < argc) drop = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--nogas")) gas = 0;
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots = argv[++i];
    }
    if (!res) { fprintf(stderr, "crash_drive: --resources DIR\n"); return 2; }
    if (gd_open(res, venue, 0) != 0) { printf("start failed\n"); return 1; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { printf("no race frame within 3000 fields\n"); return 1; }
    int pc = gcb_player_car();
    uint32_t last = 0xFFFFFFFFu;
    for (int t = 0; t < ticks; t++) {
        if (t == drop) {
            GcbCar c; gcb_car(pc, &c);
            float p[3] = { c.pos[0], c.pos[1] + 600.0f, c.pos[2] };
            gcb_place_car(pc, p, c.M);   /* the capture's 'drop' poke: y + 600 */
        }
        gcb_set_pad(0, gas ? 0x8000 : 0, (int8_t)(t >= steer ? sx : 0), 0);
        gd_tick(1);
        GcbWreck w; gcb_car_wreck(pc, &w);
        uint32_t k = (uint32_t)(w.crash & 0xFF) | (uint32_t)(w.wreck & 0xFF) << 8 | (uint32_t)(w.respawnEvent & 0xFF) << 16 | (uint32_t)(w.respawn & 0xFF) << 24;
        if (crash_t < 0 && (k & 0xFF)) crash_t = t;
        if (shots && crash_t >= 0 && (t - crash_t == 25 || t - crash_t == 55)) {
            uint64_t h = 0; uint32_t task = 0; int src = 0;
            if (gcb_hle_probe(&h, &task, &src) > 0) {
                void *snap = gcb_hle_snapshot(); uint8_t *blob = NULL; size_t len = 0;
                int n = gcb_hle_build(snap, task, &blob, &len);
                char d[512]; snprintf(d, sizeof d, "%s/c%d", shots, t - crash_t); mkdir(shots, 0755); mkdir(d, 0755);
                char f[600]; snprintf(f, sizeof f, "%s/frame.rdlf", d);
                FILE *o = fopen(f, "wb"); if (o && blob) { fwrite(blob, 1, len, o); fclose(o); }
                printf("shot +%d ticks: %d draws (source %d) -> %s\n", t - crash_t, n, src, f);
                gcb_hle_free(blob);
            }
        }
        if (k != last || (getenv("EVERY") && t % atoi(getenv("EVERY")) == 0)) {
            GcbCar c; gcb_car(pc, &c);
            printf("tick %4d crash %d wreck %d respawn_event %d respawn %d selected %d pos %.3f %.3f %.3f clock %.3f\n", t + 1, w.crash, w.wreck, w.respawnEvent,
                   w.respawn, w.selected, c.pos[0], c.pos[1], c.pos[2], w.clock);
            last = k;
        }
    }
    GcbBootInfo bi; gcb_boot_info(&bi);
    printf("faults %ld gfx tasks %ld stubs %d:", gcb_fault_count(), bi.gfx_tasks, bi.stubs);
    for (int i = 0; i < bi.stubs && i < 8; i++) printf(" %08X", bi.stub_addr[i]);
    printf("\n");
    fflush(stdout); _exit(0);
}
