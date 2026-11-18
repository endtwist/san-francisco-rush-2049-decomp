/*
 * race_countdown — the race countdown and deadline helpers.
 *
 * race_countdown runs every pre-GO frame. The countdown digit (s16 0x80152032)
 * is the time left to the deadline that the first pre-GO frame set, rounded
 * towards zero. When it reaches zero the GO state (0x100000) is requested in
 * gstate_next. race_go_reset runs at GO: it clears lead_time (0x80152018) and the
 * byte at 0x80152031, and for each car clears its record +0x108 and copies its
 * position to 0x80152218 + 12 * i. race_time_limit gives the race deadline in
 * seconds: 600 unless game_mode is 2 and track_index is 0 to 5, when it is the
 * table entry for that track (0x80111754).
 *
 * ROM: 0x800FBF2C (92 bytes)  race_countdown
 * ROM: 0x800FBE60 (120 bytes)  race_go_reset
 * ROM: 0x800FBED8 (84 bytes)  race_time_limit
 */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include "rom_calls.h"
#include "state.h"
#include "records.h"

/* 0x800FBF2C */
void race_countdown(void)
{
    f32 t = viGetTimeToDeadline() + pp_ld_f32(0x801247F8u);
    pp_st_s16(0x80152032u, (s16)pp_f2i_s32(t));
    if (!(pp_ld_s16(0x80152032u) > 0)) pp_st_u32(0x801174B8u, 0x100000u);
}

/* 0x800FBE60 */
void race_go_reset(void)
{
    s32 n = LD(g_num_cars);
    ST(g_lead_time, 0.0f);
    ST(g_lead_flag, 0);
    u32 rec = 0x80152818u, out = 0x80152218u;
    for (s32 i = 0; i < n; i++, rec += 0x3B8u, out += 12u) {
        f32 x = pp_ld_f32(rec + 8), y = pp_ld_f32(rec + 0xC), z = pp_ld_f32(rec + 0x10);
        pp_st_f32(rec + 0x108, 0.0f);
        pp_st_f32(out, x);
        STR(StuntScore_x, out, time, y);
        pp_st_f32(out + 8, z);
    }
}

/* 0x800FBED8 */
f32 race_time_limit(void)
{
    if (LD(g_game_mode) == 2) {
        s32 k = LD(g_track_index);
        if (k >= 0 && k < 6) return pp_ld_f32(0x80111754u + (u32)k * 4u);
    }
    return 600.0f;
}
