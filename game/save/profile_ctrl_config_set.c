/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : profile_ctrl_config_set
 *   ROM addr : 0x800CCE5C   size: 160 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/workbench_pilot_W1/profile_ctrl_config_set/best_2words_single_file.c : profile_ctrl_config_set (attempt, slice)
 *   oracle   : PASS on its 8 designed direct lines (handle / object / record chain in free RDRAM, the pak writer 0x800A2504
 *              patched to a logging stub), appended to test/cases.txt; promoted by hand to gen/ in cleanup lane C1 (docs/122)
 *              after support/oracle_w2.c learned the shared oracle's poke= / patch= on direct lines (docs/116 sec. 5)
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/save/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_profile_ctrl_config_set(u32 arg0, u32 arg1);

/* profile_ctrl_config_set @ 0x800CCE5C: mechanically ported by port.py */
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
