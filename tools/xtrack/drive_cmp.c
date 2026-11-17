/* tools/xtrack/drive_cmp.c — functional test of a converted road resource (docs/094-xtrack-plan.md, docs/093-n64-road-format.md).
 * Dev tool, not part of the app; extra-track lane ("xtrack").
 *
 * Same flow as tools/gate/walls_rom.c / SelfTest.walls(): headless app core
 * (Rush2049-Mac gcb.c + .gamecore/libgamecore_app.a), the game's own start for a
 * venue (gcb_standalone_start: the first race frame, car 0), AI on, the player at
 * full throttle (optional stick), N ticks. Per variant:
 *   real           the venue's own road resource, untouched
 *   <file.bin>     that road resource is put into a free (all-zero) RDRAM range at
 *                  the first race frame and the road globals are re-pointed exactly
 *                  as the loader 0x800AB638 does; mover count = the file's count[4]
 * In every variant (real included) each car's ground caches (grid leaf +0x3A0[4],
 * last poly +0x5A0[4], surface poly +0x648) are cleared at tick 0, so the variants
 * start from identical state apart from the resource.
 * Prints every car every EVERY ticks: "var t car x y z speed player raceDist lap".
 * The free range is checked: it must be zero at the start and (variant "real") still
 * zero at the end, i.e. the game never touches it during the run.
 *
 *   drive_cmp RESOURCES VENUE TICKS STEER variant...
 */
#include "gcb.h"
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static u32 be32(u32 va) { u8 *p = gc_rdram + (va & 0x7FFFFF); return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static void w32(u32 va, u32 v) { u8 *p = gc_rdram + (va & 0x7FFFFF); p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void w16(u32 va, u32 v) { u8 *p = gc_rdram + (va & 0x7FFFFF); p[0] = v >> 8; p[1] = v; }

#define CAR_BASE 0x8014A250u
#define CAR_STRIDE 0x808u
#define NCARS 8

static u32 find_free(u32 need, u32 lo, u32 hi)
{
    u32 run = 0, start = 0;
    for (u32 a = lo; a < hi; a += 16) {
        int z = 1;
        for (int k = 0; k < 16; k++) if (gc_rdram[(a & 0x7FFFFF) + k]) { z = 0; break; }
        if (z) { if (!run) start = a; run += 16; if (run >= need) return start; }
        else run = 0;
    }
    return 0;
}

static void point_road(u32 base)   /* = road_tables_init with D_801526DC = base */
{
    u8 *h = gc_rdram + (base & 0x7FFFFF);
    u32 c[6]; for (int i = 0; i < 6; i++) c[i] = (u32)h[2 * i] << 8 | h[2 * i + 1];
    u32 segs = base + 16, nodes = segs + c[0] * 132, polys = nodes + c[1] * 20, verts = polys + c[2] * 24;
    u32 movers = verts + c[3] * 8, vidx = movers + c[4] * 32, plist = vidx + c[5];
    w32(0x801526DC, base); w32(0x801526F0, base); w32(0x80152034, segs); w32(0x80124EEC, nodes);
    w32(0x801497F8, polys); w32(0x8015201C, verts); w32(0x801525EC, movers); w16(0x8015267C, c[4]);
    w32(0x80152568, vidx); w32(0x80152460, plist);
}

static void clear_caches(void)
{
    for (int i = 0; i < NCARS; i++) {
        u32 car = CAR_BASE + (u32)i * CAR_STRIDE;
        for (int w = 0; w < 4; w++) { w32(car + 0x3A0 + 4 * w, 0); w16(car + 0x5A0 + 2 * w, 0); }
        w32(car + 0x648, 0);
    }
}

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: drive_cmp RESOURCES VENUE TICKS STEER variant...\n"); return 2; }
    const char *res = argv[1];
    int venue = atoi(argv[2]), ticks = atoi(argv[3]), steer = atoi(argv[4]);
    int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 20;
    gcb_init();
    printf("# resources %s: %d ranges\n", res, gcb_resources_init(res));
    int rc = 0;
    for (int v = 5; v < argc; v++) {
        const char *var = argv[v];
        const char *vtag = strrchr(var, '/') ? strrchr(var, '/') + 1 : var;
        GcbStandaloneReq rq; gcb_standalone_venue(venue, 0, &rq);
        GcbStandaloneInfo in;
        if (gcb_standalone_start(res, &rq, &in) != 0) { printf("# %s: start failed: %s\n", var, in.error); return 2; }
        u32 orig = be32(0x801526DC);
        u32 freeb = 0, flen = 0;
        if (strcmp(var, "real")) {
            FILE *f = fopen(var, "rb");
            if (!f) { printf("# cannot open %s\n", var); return 2; }
            static u8 buf[4u << 20]; long n = (long)fread(buf, 1, sizeof buf, f); fclose(f);
            flen = (u32)((n + 15) & ~15);
            freeb = find_free(flen + 0x10000, 0x80200000u, 0x80800000u);
            if (!freeb) { printf("# %s: no free %u-byte range\n", var, flen); return 2; }
            freeb += 0x8000;                 /* keep a margin on both sides */
            memcpy(gc_rdram + (freeb & 0x7FFFFF), buf, (size_t)n);
            point_road(freeb);
        } else {
            freeb = find_free(0x90000, 0x80200000u, 0x80800000u);   /* a range the size of a converted course */
            flen = freeb ? 0x80000 : 0; if (freeb) freeb += 0x8000;
        }
        printf("# %s: original road header 0x%08X, %s 0x%08X len 0x%X; segs %u polys %u movers %u\n", var, orig,
               strcmp(var, "real") ? "new at" : "watched free range", freeb, flen,
               (unsigned)(be32(be32(0x801526F0)) >> 16), (unsigned)(be32(be32(0x801526F0) + 4) >> 16),
               (unsigned)(be32(be32(0x801526F0) + 8) >> 16));
        clear_caches();
        int pc = gcb_player_car();
        long f0 = gcb_fault_count();
        for (int t = 0; t <= ticks; t++) {
            if (t % every == 0)
                for (int i = 0; i < NCARS; i++) {
                    GcbCar c; gcb_car(i, &c);
                    if (c.kind != 1 && c.kind != 2) continue;
                    printf("%s %d %d %.4f %.4f %.4f %.3f %d %.2f %d\n", vtag, t, i,
                           c.pos[0], c.pos[1], c.pos[2], c.speed, i == pc, c.raceDist, c.lap);
                }
            if (t == ticks) break;
            gcb_set_pad(0, 0x8000, (int8_t)steer, 0);
            gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI);
        }
        if (!strcmp(var, "real") && freeb) {
            int dirty = 0;
            for (u32 k = 0; k < flen; k++) if (gc_rdram[((freeb + k) & 0x7FFFFF)]) { dirty = 1; break; }
            printf("# real: watched free range 0x%08X..+0x%X %s at the end\n", freeb, flen, dirty ? "WRITTEN" : "still zero");
            if (dirty) rc = 1;
        }
        printf("# %s: faults %ld last: %s\n", var, gcb_fault_count() - f0, gcb_last_fault());
    }
    return rc;
}
