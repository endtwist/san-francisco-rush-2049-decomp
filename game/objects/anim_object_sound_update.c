/*
 * anim_object_sound_update — per-frame update of a scene object's positioned voice.
 *
 * The state byte at obj+0x64 selects the case. State 1 repositions the voice
 * (handle at +0x60) at the object position; the volume and pitch factors
 * depend on the table entry's mode (48-byte entries at 0x80117530): mode 1
 * blends by the ratio of two values read from +0x6C (+0x10 over +0x14), mode
 * 0x12 and 0x61 use fixed factors, others use 0.75 * f + 0.25. State 2 calls
 * anim_object_sound_start_a. Otherwise, once the old voice has stopped playing, it
 * releases it and starts the entry's looping voice (track at +0x20) when sound
 * is enabled, repositioning it when the entry's mode is 1, and sets state 1.
 * The object arrives in $s0 and $s1 is left at 1, as in the ROM.
 *
 * ROM: 0x800BF45C (796 bytes)
 */
#include "pp_rt.h"

#define CLIP(h, a3, sp10) pp_call_v(0x800BF2B8u, "iiiff", "voice_position_set", 5, pp_ai(h), \
                                    pp_ai(obj + 0x38), pp_ai(0x801141B0u), pp_af(a3), pp_af(sp10))

static inline f32 bits_f(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

void pp_anim_object_sound_update(u32 obj)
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
        pp_call_v(0x800BF394u, "i", "anim_object_sound_start_a", 1, pp_ai(obj));
        return;
    }
    if (pp_call_i(0x800BF148u, "i", "voice_is_playing", 1, pp_ai(pp_ld_u32(obj + 0x60))) != 0)
        return;
    pp_call_v(0x800BF024u, "i", "voice_release", 1, pp_ai(pp_ld_u32(obj + 0x60)));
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
        v0 = pp_call_i(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(obj + 0x38), pp_ai(0x801141B0u),
                       pp_af(f0), pp_af(f20), pp_af(f22), pp_af(f20), pp_ai((u32)a2), pp_ai(0), pp_ai(t0), pp_ai(0x80));
        v1 = 0x80117530u + (u32)(s32)pp_ld_s16(obj + 0x10) * 48u;
    }
    pp_st_u32(obj + 0x60, v0);
    if ((s32)pp_ld_u32(v1 + 0x20) == 1)
        CLIP(v0, f20, f22);
    pp_st_u8(obj + 0x64, 1);
}

PPRet pp_thunk_anim_object_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_anim_object_sound_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_anim_object_sound_update = { "anim_object_sound_update", 0x800BF45Cu, "i", 'v', 32, pp_thunk_anim_object_sound_update, 'o' };
