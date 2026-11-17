/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_record_begin
 *   ROM addr : 0x800FDF88   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FDF88.c (byte-matched; lock src/blob/func_800FDF88.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_record_begin.c (see docs/058). */
#include "pp_rt.h"

void pp_race_record_begin(s32 arg0);

/* race_record_begin @ 0x800FDF88: mechanically ported by port.py */
void pp_race_record_begin(s32 arg0)
{
    {
        u32 temp_a0;
        temp_a0 = (u32)(pp_ld_s32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 76) * 1u)) + 44 * 1u)) + 1780);
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(temp_a0), pp_ai(0), pp_ai(76u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 76) * 1u)) + 8 * 1u)), pp_ai(temp_a0), pp_ai(76));
        pp_st_s8(temp_a0 + 8 * 1u, (s8)arg0);
        pp_st_s32(temp_a0 + 12 * 1u, pp_ld_s32(0x8002EB90u) & 1048575);
        pp_st_s8(temp_a0 + 4 * 1u, 1);
        pp_st_f32(temp_a0 + 16 * 1u, 0.0f);
        if (pp_ld_s8(0x80146127u) != 0)
            {
                pp_st_s8(temp_a0 + 5 * 1u, 1);
            }
        pp_st_s8(temp_a0 + 7 * 1u, (s8)pp_ld_s32(0x801117B4u + (u32)arg0 * 4u));
    }
}

PPRet pp_thunk_race_record_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_record_begin((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_record_begin = { "race_record_begin", 0x800FDF88u, "i", 'v', 32, pp_thunk_race_record_begin, 'g' };
