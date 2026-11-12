/* tools/xtrack/proto_drive.c — DEV-ONLY headless check of the RUSH_XTRACK=sf prototype
 * (gcb_xtrack_apply in Rush2049-Mac gcb.c; not original behaviour). Starts TRACK 1 by the
 * game's own load, optionally swaps in a converted road, drives the player at full
 * throttle with a pure-pursuit stick along the converted segment origins (AI off, as in
 * the app's xtrack mode), prints the player every EVERY ticks.
 *   proto_drive RESOURCES TICKS road.bin|real
 */
#include "gcb.h"
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv)
{
    if (argc < 4) return 2;
    int ticks = atoi(argv[2]); int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 60;
    gcb_init(); gcb_resources_init(argv[1]);
    GcbStandaloneReq rq; gcb_standalone_venue(0, 0, &rq);
    GcbStandaloneInfo in;
    if (gcb_standalone_start(argv[1], &rq, &in) != 0) { printf("start failed %s\n", in.error); return 2; }
    int pc = gcb_player_car(); GcbCar c; gcb_car(pc, &c);
    printf("# start pos %.1f %.1f %.1f M %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f\n", c.pos[0], c.pos[1], c.pos[2],
           c.M[0], c.M[1], c.M[2], c.M[3], c.M[4], c.M[5], c.M[6], c.M[7], c.M[8]);
    int sw = strcmp(argv[3], "real") != 0;
    float seg[400][3]; int nseg = 0;
    if (sw) {
        if (gcb_xtrack_apply(argv[3]) != 0) return 3;
        FILE *f = fopen(argv[3], "rb"); static unsigned char b[1 << 20]; fread(b, 1, sizeof b, f); fclose(f);
        nseg = b[0] << 8 | b[1];
        for (int s = 0; s < nseg && s < 400; s++) for (int k = 0; k < 3; k++) {
            unsigned char *p = b + 16 + s * 132 + 4 * k; unsigned u = (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
            memcpy(&seg[s][k], &u, 4); }
    }
    float p0[3]; gcb_car(pc, &c); memcpy(p0, c.pos, 12);
    long f0 = gcb_fault_count(); int guards = 0; int tgt = 1; float minY = 1e9f, maxDrop = 0;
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
        gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE);
        if (sw && gcb_xtrack_guard()) { guards++; gcb_car(pc, &c); float bd = 1e30f;   /* re-aim at the segment after the snap */
            for (int s = 0; s < nseg; s++) { float dx = seg[s][0]-c.pos[0], dz = seg[s][2]-c.pos[2]; if (dx*dx+dz*dz < bd) { bd = dx*dx+dz*dz; tgt = (s + 1) % nseg; } } }
    }
    gcb_car(pc, &c);
    printf("# guard snaps %d\n", guards);
    printf("# moved %.1f ft; min y %.1f; reached seg %d; faults %ld last %s\n",
           sqrtf((c.pos[0]-p0[0])*(c.pos[0]-p0[0]) + (c.pos[2]-p0[2])*(c.pos[2]-p0[2])), minY, tgt, gcb_fault_count() - f0, gcb_last_fault());
    return 0;
}
