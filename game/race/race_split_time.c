/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_split_time
 *   ROM addr : 0x800D2458   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D2458.c (byte-matched; lock src/blob/func_800D2458.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_split_time.c (see docs/058). */
#include "pp_rt.h"

void pp_race_split_time(s32 arg0, f32 arg1);

/* race_split_time @ 0x800D2458: mechanically ported by port.py */
void pp_race_split_time(s32 arg0, f32 arg1)
{
    {
        u32 temp_v1;
        ;
        pp_st_f32(0x80142740u + (u32)arg0 * 4u, 6.0f);
        pp_st_f32(0x80142770u + (u32)arg0 * 4u, arg1 - pp_ld_f32(0x80142AC8u + (u32)arg0 * 4u));
        pp_st_f32(0x80142AC8u + (u32)arg0 * 4u, arg1);
        (s32)pp_call_i(0x800D2128u, "fii", "time_to_digits", 3, pp_af(arg1), pp_ai((u32)(arg0 * 8) * 1u + 0x80143AC8u), pp_ai(102));
    }
}

PPRet pp_thunk_race_split_time(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_split_time((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_race_split_time = { "race_split_time", 0x800D2458u, "if", 'v', 32, pp_thunk_race_split_time, 'g' };
