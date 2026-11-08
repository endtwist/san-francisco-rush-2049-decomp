/* gamecore/race/race_modes.c — hand decompilations of the race-mode helpers
 * (docs/066 sec. 5).
 *
 * 0x800D169C race_route_progress (556 bytes; ROM 0x800D169C..0x800D18C7, the
 * following 0x800D18C8 / 0x800D18D0 are empty `jr ra` stubs). Mode-5 progress
 * along the route: finds the route point closest to record 0's position
 * (0x80152818 + 8) among the u16 0x801407F0 points (s16 x,y,z, stride 6, at
 * u32 0x801407F4), rounds to the even segment start, steps one segment back
 * when record 0 is behind it (dot product < 0), and keeps the maximum in
 * s16 0x8014AA14.
 *
 * ROM details reproduced:
 *  - the initial best distance is the f32 at 0x80124174 (read from the
 *    mirror, not compiled in);
 *  - the best index lives in the stack slot sp+0x60 of the ROM frame (0x68
 *    bytes) and is NOT initialised: with no route points, or none closer
 *    than the initial distance, the ROM uses whatever that slot holds. The C
 *    reads the same slot of the shadow stack (PP_FRAME of the same size at
 *    the same depth), so it sees the same stale word — the ROM behaviour,
 *    garbage included (docs/056 sec. 9: model the ROM, never invent).
 */
#include "ported/rt/pp_rt.h"
#include "race/race.h"

#define G_ROUTE_N     0x801407F0u   /* u16 route point count */
#define G_ROUTE_PTS   0x801407F4u   /* u32 -> s16[3] points, stride 6 */
#define G_FAR         0x80124174u   /* f32 initial best distance */
#define G_REC0_POS    0x80152820u   /* f32[3] record 0 position */
#define G_PROGRESS    0x8014AA14u   /* s16 furthest segment reached */

static void progress_max(s32 idx)
{
    if (pp_ld_s16(G_PROGRESS) < idx) pp_st_s16(G_PROGRESS, (s16)idx);
}

void race_route_progress(void)
{
    PP_FRAME(fp, 0x68);
    s32 n = (s32)pp_ld_u16(G_ROUTE_N);
    f32 x = pp_ld_f32(G_REC0_POS), y = pp_ld_f32(G_REC0_POS + 4), z = pp_ld_f32(G_REC0_POS + 8);
    f32 best = pp_ld_f32(G_FAR);
    if (n > 0) {
        s32 idx = pp_ld_s32(fp + 0x60);          /* stale stack slot (see header) */
        u32 pt = pp_ld_u32(G_ROUTE_PTS);
        for (s32 i = 0; i < n; i++, pt += 6) {
            f32 dx = (f32)pp_ld_s16(pt) - x;
            f32 dy = (f32)pp_ld_s16(pt + 2) - y;
            f32 dz = (f32)pp_ld_s16(pt + 4) - z;
            f32 d = dx * dx + dy * dy + dz * dz;
            if (d < best) { best = d; idx = i; }
        }
        pp_st_s32(fp + 0x60, idx);
    }
    s32 idx = pp_ld_s32(fp + 0x60);
    if (idx & 1) { progress_max(idx - 1); return; }

    u32 p = pp_ld_u32(G_ROUTE_PTS) + (u32)idx * 6u;
    f32 v0 = (f32)pp_ld_s16(p + 6) - (f32)pp_ld_s16(p);
    f32 v1 = (f32)pp_ld_s16(p + 8) - (f32)pp_ld_s16(p + 2);
    f32 v2 = (f32)pp_ld_s16(p + 10) - (f32)pp_ld_s16(p + 4);
    f32 w0 = pp_ld_f32(G_REC0_POS) - (f32)pp_ld_s16(p);
    f32 w1 = pp_ld_f32(G_REC0_POS + 4) - (f32)pp_ld_s16(p + 2);
    f32 w2 = pp_ld_f32(G_REC0_POS + 8) - (f32)pp_ld_s16(p + 4);
    f32 dot = v2 * w2 + (v0 * w0 + v1 * w1);
    if (dot < 0.0f && idx > 0) idx -= 2;
    progress_max(idx);
}
