/* tools/gate/crash_drive.c — DEVELOPMENT tool (docs/078): the app's standalone venue start
 * (gcb_standalone_start, no snapshot) and a wreck pad script, as RUSH_SELFTEST=crash runs it:
 * A (gas) from tick 0, stick x SX from tick STEER (wall scenario: 0x50 = 80 from 400, the
 * emulator program of tools/gate/crash_capture.py 'wall'), N ticks of gcb_step (input +
 * race + AI). Prints every tick where the player car's crash byte car+0x640, wreck state
 * rec+0x358, rec+0xED, +0x6C4 or +0x71C changes, with the position, and the live frames.
 * --drop T --nogas: the 'drop' scenario (lift the player car 600 ft at tick T, no input).
 * --shots DIR: after the crash, the player's effect-record handles (0x80154660 + slot*0x190:
 * +0 / +0x54 / +0xA8 / +0xFC explosion, +0x150 fire) are printed every 6 ticks, and the live
 * frames 25 and 55 ticks after the crash (the emulator screenshots of docs/078 sec. 6 are
 * crash + 25 / + 55 polls) are written as DIR/c25/frame.rdlf, DIR/c55/frame.rdlf (packed HLE
 * frames for tools/render/rhle_render).
 * usage: crash_drive --resources DIR [--venue V] [--steer T] [--sx X] [--ticks N] [--drop T] [--nogas] */
#include "gcb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static float bf(uint32_t a) { uint32_t u = gcb_ru32(a); float f; memcpy(&f, &u, 4); return f; }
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
    gcb_init(); gcb_resources_init(res);
    GcbStandaloneReq rq; gcb_standalone_venue(venue, 0, &rq);
    GcbStandaloneInfo in;
    if (gcb_standalone_start(res, &rq, &in) != 0) { printf("start failed: %s\n", in.error); return 1; }
    int pc = gcb_player_car();
    uint32_t car = 0x8014A250u + (uint32_t)pc * 0x808u, rec = 0x80152818u + (uint32_t)pc * 0x3B8u;
    uint32_t last = 0xFFFFFFFFu;
    for (int t = 0; t < ticks; t++) {
        if (t == drop) gcb_wf32(car + 0x230, bf(car + 0x230) + 600.0f);   /* the capture's 'drop' poke (addf car+0x230 600) */
        gcb_set_pad(0, gas ? 0x8000 : 0, (int8_t)(t >= steer ? sx : 0), 0);
        gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI);
        uint32_t k = (gcb_ru32(car + 0x640) >> 24) | ((gcb_ru32(rec + 0x358) >> 24) << 8) | (((gcb_ru32(rec + 0xEC) >> 16) & 0xFF) << 16)
                   | ((gcb_ru32(car + 0x6C4) >> 16) & 0xFF) << 24;
        if (crash_t < 0 && (k & 0xFF)) crash_t = t;
        if (shots && crash_t >= 0) {
            uint32_t fx = 0x80154660u + (uint32_t)pc * 0x190u;
            if ((t - crash_t) % 6 == 0 && t - crash_t <= 60)
                printf("fx +%d ticks: %08X %08X %08X %08X fire %08X\n", t - crash_t, gcb_ru32(fx), gcb_ru32(fx + 0x54), gcb_ru32(fx + 0xA8), gcb_ru32(fx + 0xFC), gcb_ru32(fx + 0x150));
            if (t - crash_t == 25 || t - crash_t == 55) {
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
        }
        if (k != last || (getenv("EVERY") && t % atoi(getenv("EVERY")) == 0)) {
            printf("tick %4d crash %d w358 %d ed %d 6C4 %d 71C %d pos %.3f %.3f %.3f t714 %.3f\n", t + 1, (int8_t)(k & 0xFF), (int8_t)((k >> 8) & 0xFF),
                   (int8_t)((k >> 16) & 0xFF), (int16_t)(gcb_ru32(car + 0x6C4) >> 16), (int16_t)(gcb_ru32(car + 0x71C) >> 16),
                   bf(car + 0x22C), bf(car + 0x230), bf(car + 0x234), bf(car + 0x714));
            last = k;
        }
    }
    GcbLiveInfo li; gcb_live_info(&li);
    printf("faults %ld live frames %ld stubs %d:", gcb_fault_count(), li.frames, li.nstubs);
    for (int i = 0; i < li.nstubs && i < 8; i++) printf(" %08X", li.stub_addr[i]);
    printf("\n");
    fflush(stdout); _exit(0);
}
