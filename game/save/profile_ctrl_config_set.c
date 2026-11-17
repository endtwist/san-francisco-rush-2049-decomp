/*
 * profile_ctrl_config_set — copies a new 11-byte control config into a profile.
 *
 * Takes a profile handle and a pointer to an 11-byte control config. When the
 * handle has profile data and the config at profile +60 differs from the new one
 * (memcmp), the new bytes are copied to the handle's object (+33) and to the
 * profile (+60), the checksum word at +56 is recomputed over them and 15 bytes
 * from +56 are marked dirty in the pak note.
 *
 * ROM: 0x800CCE5C (160 bytes)
 */
#include "pp_rt.h"

void pp_profile_ctrl_config_set(u32 arg0, u32 arg1);

void pp_profile_ctrl_config_set(u32 arg0, u32 arg1)
{
    {
        u32 sp24;
        if (pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u) != 0)
            {
                sp24 = pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
                if ((s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(sp24 + 60 * 1u), pp_ai(arg1), pp_ai(11)) != 0)
                    {
                        (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(arg0) + 33 * 1u), pp_ai(arg1), pp_ai(11));
                        (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(sp24 + 60 * 1u), pp_ai(arg1), pp_ai(11));
                        pp_st_s32(sp24 + 56 * 1u, (s32)pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(sp24 + 60 * 1u), pp_ai(11)));
                        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai(sp24 + 56 * 1u), pp_ai(15));
                    }
            }
    }
}

PPRet pp_thunk_profile_ctrl_config_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_ctrl_config_set(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_ctrl_config_set = { "profile_ctrl_config_set", 0x800CCE5Cu, "ii", 'v', 32, pp_thunk_profile_ctrl_config_set, 'g' };
