/*
 * track_data_release — releases the loaded track data.
 *
 * Clears the pointers 0x80149818 and 0x80149B80, runs player_xform_table_clear,
 * releases the three resource slots whose ids are held at 0x80143A18,
 * 0x80143A20 and 0x80143A28, and zeroes the 44 bytes at 0x80143A10.
 *
 * ROM: 0x800B912C (104 bytes)
 */
#include "pp_rt.h"

void pp_track_data_release(s32 arg0);

/* track_data_release @ 0x800B912C */
void pp_track_data_release(s32 arg0)
{
    {
        pp_st_s32(0x80149818u, 0);
        pp_st_s32(0x80149B80u, 0);
        pp_call_v(0x800B90F8u, "", "player_xform_table_clear", 0);
        pp_call_v(0x80096130u, "i", "res_slot_release", 1, pp_ai((u32)pp_ld_s32(0x80143A18u)));
        pp_call_v(0x80096130u, "i", "res_slot_release", 1, pp_ai((u32)pp_ld_s32(0x80143A20u)));
        pp_call_v(0x80096130u, "i", "res_slot_release", 1, pp_ai((u32)pp_ld_s32(0x80143A28u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80143A10u), pp_ai(0), pp_ai(44u));
    }
}

PPRet pp_thunk_track_data_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_data_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_track_data_release = { "track_data_release", 0x800B912Cu, "i", 'v', 32, pp_thunk_track_data_release, 'g' };
