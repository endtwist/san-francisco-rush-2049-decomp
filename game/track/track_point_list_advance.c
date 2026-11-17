/*
 * track_point_list_advance — steps to the next entry of the current track's point list.
 *
 * The list is chosen by the track selector 0x8014978C (plus 6 when the byte at
 * 0x80152570 is set). Its cursor (s16 at 0x801613D0 + 2 * index) is moved on
 * by one and wraps to 0 at the list length (0x80117408). The entry at the
 * cursor in the list at 0x801173D8[index] is stored in 0x80154348.
 *
 * ROM: 0x800B9284 (136 bytes)
 */
#include "pp_rt.h"

void pp_track_point_list_advance(void);

/* track_point_list_advance @ 0x800B9284 */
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
