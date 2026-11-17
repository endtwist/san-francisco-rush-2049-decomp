/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_point_list_advance
 *   ROM addr : 0x800B9284   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B9284.c (byte-matched; lock src/blob/func_800B9284.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/track_point_list_advance.c (see docs/058). */
#include "pp_rt.h"

void pp_track_point_list_advance(void);

/* track_point_list_advance @ 0x800B9284: mechanically ported by port.py */
void pp_track_point_list_advance(void)
{
    {
        s32 index;
        s32 next;
        if (pp_ld_s8(0x80152570u))
            index = pp_ld_s8(0x8014978Cu) + 6;
        else
            index = pp_ld_s8(0x8014978Cu);
        next = pp_ld_s16(0x801613D0u + (u32)index * 2u) + 1;
        if (next < 0 || next >= pp_ld_s16(0x80117408u + (u32)index * 2u))
            next = 0;
        pp_st_s16(0x801613D0u + (u32)index * 2u, (s16)next);
        pp_st_s16(0x80154348u, pp_ld_s16(pp_ld_u32(0x801173D8u + (u32)index * 4u) + (u32)next * 2u));
    }
}

PPRet pp_thunk_track_point_list_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_point_list_advance();
    return r;
}
const PPPortInfo pp_info_track_point_list_advance = { "track_point_list_advance", 0x800B9284u, "", 'v', 32, pp_thunk_track_point_list_advance, 'g' };
