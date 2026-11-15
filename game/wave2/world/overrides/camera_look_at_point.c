/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : camera_look_at_point   ROM addr : 0x800BF45C   size: 796 bytes
 *   source   : hand-decompiled from the ROM disassembly. Candidates: work/... base.c is an
 *              empty stub, src/game/game.c's draft diverges (39/104).
 * IPA (-O3 camera group): the camera object arrives in s0 (oracle argmap args=s0);
 * s1 is clobbered (=1). camera_aspect_ratio also takes the object in s0 (ROM-callee map
 * 800BF394 s0). State byte obj+0x64: 1 = track a target (blend by the target's x/y ratio),
 * 2 = aspect-ratio mode, else (re)acquire a target from the per-view table 0x80117530. */
#include "pp_rt.h"

#define CLIP(h, a3, sp10) pp_call_v(0x800BF2B8u, "iiiff", "camera_clip_planes", 5, pp_ai(h), \
                                    pp_ai(obj + 0x38), pp_ai(0x801141B0u), pp_af(a3), pp_af(sp10))

static inline f32 bits_f(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

void pp_camera_look_at_point(u32 obj)
{
    s8 st = pp_ld_s8(obj + 0x64);
    if (st == 1) {
        s32 h = (s32)pp_ld_u32(obj + 0x60);
        if (h == -1) return;
        s32 mode = (s32)pp_ld_u32(0x80117550u + (u32)(s32)pp_ld_s16(obj + 0x10) * 48u);
        f32 f22 = 1.0f, f0 = 1.0f;
        if (mode == 1) {
            u32 t = pp_ld_u32(obj + 0x6C);
            s32 v1 = pp_cv_s32(pp_ld_f32(t + 0x14));
            s32 a0 = pp_cv_s32(pp_ld_f32(t + 0x10));
            if (v1 == 0) v1 = a0 != 0 ? a0 : 1;
            s32 ax = a0 < 0 ? -a0 : a0, vx = v1 < 0 ? -v1 : v1;
            f32 r = ((f32)ax / (f32)vx) * 0.5f + 0.5f;
            f0 = r < 0.0f ? 0.0f : (1.0f < r ? 1.0f : r);
        }
        if (mode == 0x12)
            CLIP((u32)h, bits_f(0x3F4CCCCDu), f22);
        else if (mode == 0x61)
            CLIP((u32)h, f22, 0.75f);
        else
            CLIP((u32)h, 0.75f * f0 + 0.25f, f0);
        return;
    }
    if (st == 2) {
        pp_call_v(0x800BF394u, "i", "camera_aspect_ratio", 1, pp_ai(obj));
        return;
    }
    if (pp_call_i(0x800BF148u, "i", "leaderboard_update", 1, pp_ai(pp_ld_u32(obj + 0x60))) != 0)
        return;
    pp_call_v(0x800BF024u, "i", "results_screen_update", 1, pp_ai(pp_ld_u32(obj + 0x60)));
    u32 v1 = 0x80117530u + (u32)(s32)pp_ld_s16(obj + 0x10) * 48u;
    s32 a2 = (s32)pp_ld_u32(v1 + 0x20);
    if (a2 == -1) {
        pp_st_u32(obj + 0x60, (u32)-1);
        pp_st_u8(obj + 0x64, 1);
        return;
    }
    f32 f20 = 0.0f, f22 = 1.0f;
    u32 v0;
    if (pp_ld_s8(0x8010FFC0u) == 0) {
        v0 = (u32)-1;
    } else {
        f32 f0 = pp_ld_f32(v1 + 0x2C);
        u32 t0 = pp_ld_u32(v1 + 0x28);
        v0 = pp_call_i(0x800AED64u, "iiffffiiii", "camera_target_track", 10, pp_ai(obj + 0x38), pp_ai(0x801141B0u),
                       pp_af(f0), pp_af(f20), pp_af(f22), pp_af(f20), pp_ai((u32)a2), pp_ai(0), pp_ai(t0), pp_ai(0x80));
        v1 = 0x80117530u + (u32)(s32)pp_ld_s16(obj + 0x10) * 48u;
    }
    pp_st_u32(obj + 0x60, v0);
    if ((s32)pp_ld_u32(v1 + 0x20) == 1)
        CLIP(v0, f20, f22);
    pp_st_u8(obj + 0x64, 1);
}

PPRet pp_thunk_camera_look_at_point(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_camera_look_at_point(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_camera_look_at_point = { "camera_look_at_point", 0x800BF45Cu, "i", 'v', 32, pp_thunk_camera_look_at_point, 'o' };
