/* tools/gate/standalone_drive.c — DEVELOPMENT / validation tool (docs/075 sec. 5):
 * the app's venue start (gcb_standalone_start, same library + GameCoreBridge as the
 * app) then N ticks of gcb_step (input + race + AI, the app's flags) with A held
 * from tick --gas-from, printing every 2nd tick the game state 0x801174B4 and the
 * player car's velocity / position (0x8014A250 + 0x220 / + 0x22C) in the format of
 * the emulator's PEEK lines (tools/gate/emu/capture_venue.py --drive), so that the
 * first seconds after the first race frame can be compared with the ROM.
 * usage: standalone_drive --resources DIR --venue V [--car C] [--ticks N] [--gas-from T] */
#include "gcb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
    gcb_init();
    gcb_resources_init(res);
    GcbStandaloneReq rq; gcb_standalone_venue(venue, car, &rq);
    GcbStandaloneInfo in;
    if (gcb_standalone_start(res, &rq, &in) != 0) { printf("start failed: %s\n", in.error); return 1; }
    int flags = GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI;
    for (int t = 0; t < ticks; t++) {
        if (t % 2 == 0) {
            printf("TICK %4d state=0x%08X 8014A470:", t, gcb_ru32(0x801174B4u));
            for (int k = 0; k < 6; k++) printf(" %08X", gcb_ru32(0x8014A470u + 4u * (unsigned)k));
            printf("\n");
        }
        gcb_set_pad(0, t >= gas ? 0x8000 : 0, 0, 0);
        gcb_step(flags);
    }
    printf("faults %ld\n", gcb_fault_count());
    fflush(stdout);
    _exit(0);
}
