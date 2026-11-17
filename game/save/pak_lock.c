/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_lock
 *   ROM addr : 0x8008A704   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_rumble_thread/group.c (byte-matched; lock src/blob/groups/frontier_rumble_thread/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_lock.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_8008A6FC(void);
void pp_pak_lock(void);

static /* func_8008A6FC @ 0x8008A6FC: mechanically ported by port.py */
void pp_func_8008A6FC(void)
{
    {
        pp_st_s8(0x8011194Cu, 1);
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
    }
}

/* pak_lock @ 0x8008A704: mechanically ported by port.py */
void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        if (!pp_ld_s8(0x8011194Cu))
            {
                pp_func_8008A6FC();
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 0), pp_ai(1));
    }
}

PPRet pp_thunk_pak_lock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_lock();
    return r;
}
const PPPortInfo pp_info_pak_lock = { "pak_lock", 0x8008A704u, "", 'v', 32, pp_thunk_pak_lock, 'g' };
