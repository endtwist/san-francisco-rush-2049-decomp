/* tools/xtrack/proto_drive.c — DEV-ONLY headless check of the RUSH_XTRACK=sf prototype (not original behaviour). Starts TRACK 1 by the
 * game's own load (gcb_boot_quickstart), optionally swaps in a converted road (gcb_road_swap), drives the player at full
 * throttle with a pure-pursuit stick along the converted segment origins (AI off, as in
 * the app's xtrack mode), prints the player every EVERY ticks. (The prototype's off-road guard snap of the old gcb_xtrack_guard is not
 * part of the current bridge: the run reports min y and the segment reached instead.)
 *   proto_drive RESOURCES TICKS road.bin|real
 */
#include "gcb_drive.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv)
{
    if (argc < 4) return 2;
    int ticks = atoi(argv[2]); int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 60;
    if (gd_open(argv[1], 0, 0) != 0) { printf("start failed\n"); return 2; }
    if (gd_run_until_state(GD_STATE_RACE_FRAME, 3000) < 0) { printf("no race frame within 3000 fields\n"); return 2; }
    int pc = gcb_player_car(); GcbCar c; gcb_car(pc, &c);
    printf("# start pos %.1f %.1f %.1f M %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f\n", c.pos[0], c.pos[1], c.pos[2],
           c.M[0], c.M[1], c.M[2], c.M[3], c.M[4], c.M[5], c.M[6], c.M[7], c.M[8]);
    int sw = strcmp(argv[3], "real") != 0;
    float seg[400][3]; int nseg = 0;
    if (sw) {
        FILE *f = fopen(argv[3], "rb"); static unsigned char b[1 << 20]; size_t bn = f ? fread(b, 1, sizeof b, f) : 0; if (f) fclose(f);
        if (!bn || gcb_road_swap(b, bn) != 0) return 3;
        gcb_set_ai_enabled(0);   /* the app's xtrack mode: AI off */
        nseg = b[0] << 8 | b[1];
        for (int s = 0; s < nseg && s < 400; s++) for (int k = 0; k < 3; k++) {
            unsigned char *p = b + 16 + s * 132 + 4 * k; unsigned u = (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
            memcpy(&seg[s][k], &u, 4); }
    }
    float p0[3]; gcb_car(pc, &c); memcpy(p0, c.pos, 12);
    long f0 = gcb_fault_count(); int tgt = 1; float minY = 1e9f, maxDrop = 0;
    for (int t = 0; t <= ticks; t++) {
        gcb_car(pc, &c);
        if (c.pos[1] < minY) minY = c.pos[1];
        int8_t stick = 0; float vmax = getenv("VMAX") ? atof(getenv("VMAX")) : 110.f; unsigned short btn = 0x8000;
        if (sw) {   /* advance the target segment when close, steer toward it */
            for (int g = 0; g < 4; g++) { float dx = seg[tgt][0] - c.pos[0], dz = seg[tgt][2] - c.pos[2];
                if (dx * dx + dz * dz < 120.f * 120.f) tgt = (tgt + 1) % nseg; }
            float dx = seg[tgt][0] - c.pos[0], dz = seg[tgt][2] - c.pos[2];
            int col = getenv("RUSH_XTRACK_FWD") ? atoi(getenv("RUSH_XTRACK_FWD")) : 2;
            float fx = -c.M[col], fz = -c.M[6 + col];
            if (c.speed > 15.f) { fx = c.vel[0]; fz = c.vel[2]; }
            float cr = fz * dx - fx * dz, dt = fx * dx + fz * dz;   /* sign: tuned by SGN */
            float a = atan2f(cr, dt) * (getenv("SGN") ? atof(getenv("SGN")) : 1.f);
            float s = a * 120.f; if (s > 80) s = 80; if (s < -80) s = -80; stick = (int8_t)s;
            if (c.speed > vmax || (fabsf(a) > 0.35f && c.speed > 0.5f * vmax)) btn = 0;
        }
        if (t % every == 0) printf("t %d pos %.1f %.1f %.1f speed %.1f seg %d stick %d\n", t, c.pos[0], c.pos[1], c.pos[2], c.speed, tgt, stick);
        if (t == ticks) break;
        gcb_set_pad(0, btn, stick, 0);
        gd_tick(1);
    }
    gcb_car(pc, &c);
    printf("# moved %.1f ft; min y %.1f; reached seg %d; faults %ld last %s\n",
           sqrtf((c.pos[0]-p0[0])*(c.pos[0]-p0[0]) + (c.pos[2]-p0[2])*(c.pos[2]-p0[2])), minY, tgt, gcb_fault_count() - f0, gcb_last_fault());
    return 0;
}
