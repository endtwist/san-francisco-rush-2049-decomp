/* gamecore/race/race_countdown.c — hand decompilations of the small race
 * state helpers called by race_state_update 0x800FBF88 (docs/066 sec. 7):
 *
 *   0x800FBF2C race_countdown (92 B): every pre-GO frame. The countdown digit
 *     s16 0x80152032 = trunc(0x80001578() + f32 0x801247F8) (time left to the
 *     deadline set by the first pre-GO frame, + 0.999 from the literal pool,
 *     read from the mirror); when it is <= 0 the GO state 0x100000 is
 *     requested (u32 0x801174B8). This is the GO trigger.
 *   0x800FBE60 race_go_reset (120 B): at GO. f32 0x80152018 = 0, s8
 *     0x80152031 = 0, and per car (s8 0x80152744) rec+0x108 = 0 and the f32[3]
 *     0x80152218 + i*12 = rec position (rec +8..+0x10).
 *   0x800FBED8 race_time_limit (84 B): the race deadline in seconds: mode 2
 *     with 0 <= s8 0x8014978C < 6 -> f32 0x80111754[that], else 600.0 (lui
 *     immediate).
 *
 * 0x800FBE30 (48 B) is a loop over the local players with an empty body (no
 * memory effect, nothing to port or to validate: VACUOUS by docs/059). */
#include "ported/rt/pp_rt.h"
#include "race/race.h"

/* 0x800FBF2C */
void race_countdown(void)
{
    f32 t = pp_call_f(0x80001578u, "", "func_80001578", 0) + pp_ld_f32(0x801247F8u);
    pp_st_s16(0x80152032u, (s16)pp_f2i_s32(t));
    if (!(pp_ld_s16(0x80152032u) > 0)) pp_st_u32(0x801174B8u, 0x100000u);
}

/* 0x800FBE60 */
void race_go_reset(void)
{
    s32 n = pp_ld_s8(0x80152744u);
    pp_st_f32(0x80152018u, 0.0f);
    pp_st_s8(0x80152031u, 0);
    u32 rec = 0x80152818u, out = 0x80152218u;
    for (s32 i = 0; i < n; i++, rec += 0x3B8u, out += 12u) {
        f32 x = pp_ld_f32(rec + 8), y = pp_ld_f32(rec + 0xC), z = pp_ld_f32(rec + 0x10);
        pp_st_f32(rec + 0x108, 0.0f);
        pp_st_f32(out, x);
        pp_st_f32(out + 4, y);
        pp_st_f32(out + 8, z);
    }
}

/* 0x800FBED8 */
f32 race_time_limit(void)
{
    if (pp_ld_s32(0x8014A110u) == 2) {
        s32 k = pp_ld_s8(0x8014978Cu);
        if (k >= 0 && k < 6) return pp_ld_f32(0x80111754u + (u32)k * 4u);
    }
    return 600.0f;
}
