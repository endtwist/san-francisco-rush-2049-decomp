/* tools/xtrack/ground_cmp.c — run the decompiled wheel ground query 0x800C6AA0
 * (gamecore/track/track_collision.c, bit-exact against the ROM, docs/044) on a road
 * resource file, for query points read from stdin ("x y z" per line, N64 world feet).
 * Dev tool for the extra-track lane (docs/093-n64-road-format.md sec. 4). No game boot: an 8 MB image
 * holds the game's data section (code/gamecode/data_8010FD80.bin: the identity matrix
 * and edge tolerances the query reads) and the resource at 0x80400000; the road
 * globals are set as the loader 0x800AB638 does. Each query starts with clear caches.
 * Output per point: "hit surf poly seg h f0..f8" (hit 0 = no ground).
 *   ground_cmp DATA_8010FD80.bin ROAD.bin < points.txt
 */
#include "track_collision.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void w32(u8 *img, u32 va, u32 v) { u8 *p = img + (va - TRK_RDRAM_BASE); p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void w16(u8 *img, u32 va, u32 v) { u8 *p = img + (va - TRK_RDRAM_BASE); p[0] = v >> 8; p[1] = v; }

static long load(u8 *img, const char *path, u32 va, long max)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(2); }
    long n = (long)fread(img + (va - TRK_RDRAM_BASE), 1, (size_t)max, f);
    fclose(f);
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: ground_cmp DATA_8010FD80.bin ROAD.bin < points\n"); return 2; }
    u8 *img = calloc(1, TRK_RDRAM_SIZE);
    trk_mem_attach(img);
    load(img, argv[1], 0x8010FD80u, 0x80000);
    const u32 base = 0x80400000u, car = 0x80300000u;
    load(img, argv[2], base, 0x3C0000);
    u8 *h = img + (base - TRK_RDRAM_BASE);
    u32 c[6]; for (int i = 0; i < 6; i++) c[i] = (u32)h[2 * i] << 8 | h[2 * i + 1];
    u32 segs = base + 16, nodes = segs + c[0] * 132, polys = nodes + c[1] * 20, verts = polys + c[2] * 24;
    u32 movers = verts + c[3] * 8, vidx = movers + c[4] * 32, plist = vidx + c[5];
    w32(img, 0x801526DC, base); w32(img, 0x801526F0, base); w32(img, 0x80152034, segs); w32(img, 0x80124EEC, nodes);
    w32(img, 0x801497F8, polys); w32(img, 0x8015201C, verts); w32(img, 0x801525EC, movers); w16(img, 0x8015267C, c[4]);
    w32(img, 0x80152568, vidx); w32(img, 0x80152460, plist);
    float pt[3];
    while (scanf("%f %f %f", &pt[0], &pt[1], &pt[2]) == 3) {
        memset(img + (car - TRK_RDRAM_BASE), 0, 0x808);
        f32 out[3] = {0}, mat[9] = {0};
        s32 surf = 0;
        trk_wheel_ground(car, pt, out, &surf, mat, 0);
        u32 hit = trk_r32(car + CAR_GRID_CACHE) != 0 && out[1] != pt[1] + 200.0f;
        u32 pidx = trk_r16(car + CAR_LAST_POLY);
        printf("%u %d %u %.5f", hit, surf, pidx, out[1]);
        for (int k = 0; k < 9; k++) printf(" %.6f", mat[k]);
        printf("\n");
    }
    return 0;
}
