/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A704
 *   ROM addr : 0x8008A704   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_rumble_thread/group.c (byte-matched; lock src/blob/groups/frontier_rumble_thread/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A704.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_8008A6FC(void);
void pp_func_8008A704(void);

static /* func_8008A6FC @ 0x8008A6FC: mechanically ported by port.py */
void pp_func_8008A6FC(void)
{
    {
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

/* func_8008A704 @ 0x8008A704: mechanically ported by port.py */
void pp_func_8008A704(void)
{
    PP_FRAME(_fp, 8);
    {
        if ((!pp_ld_s8(0x8011194Cu)))
            {
                pp_func_8008A6FC();
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
    }
}

PPRet pp_thunk_func_8008A704(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A704();
    return r;
}
const PPPortInfo pp_info_func_8008A704 = { "func_8008A704", 0x8008A704u, "", 'v', 32, pp_thunk_func_8008A704, 'g' };
