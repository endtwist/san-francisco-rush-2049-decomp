/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : unlocks_msg_update
 *   ROM addr : 0x800F2718   size: 368 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800F2718_grp/unlocks_msg_update.c (byte-matched; lock src/blob/groups/func_800F2718_grp/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/unlocks/unlocks_msg_update.c (see docs/058). */
#include "pp_rt.h"

void pp_unlocks_msg_update(void);

/* unlocks_msg_update @ 0x800F2718: mechanically ported by port.py */
void pp_unlocks_msg_update(void)
{
    {
        s32 i;
        s32 done;
        done = 1;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_s8(0x80142694u + (u32)i * 1u) == 1)
                    {
                        if ((pp_ld_s32(0x8014A118u + (u32)i * 76u + 4 /*.unk04*/) & 3) || (s32)pp_call_i(0x800015BCu, "i", "viDeadlinePassed", 1, pp_ai((u32)pp_ld_s32(0x8014A118u + (u32)i * 76u + 4 /*.unk04*/))))
                            {
                                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)pp_ld_s32(0x8014A118u + (u32)i * 76u + 4 /*.unk04*/)));
                                pp_st_s8(0x80142694u + (u32)i * 1u, 0);
                            }
                    }
                else
                    if (pp_ld_u32(0x80149418u + (u32)i * 4u) != 0)
                        {
                            pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(pp_ld_u32(0x80149418u + (u32)i * 4u)));
                            pp_st_u32(0x80149418u + (u32)i * 4u, 0);
                        }
            }
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_s8(0x80142694u + (u32)i * 1u) == 1)
                    {
                        done = 0;
                    }
            }
        if (done == 1)
            {
                if (pp_ld_s8(0x80143CE8u))
                    {
                        pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(2));
                    }
                else
                    if (pp_ld_s32(0x8014A110u) == 0 || pp_ld_s32(0x8014A110u) == 3 || pp_ld_s32(0x8014A110u) == 2)
                        {
                            pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(3));
                        }
                    else
                        {
                            pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(0));
                        }
            }
    }
}

PPRet pp_thunk_unlocks_msg_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_unlocks_msg_update();
    return r;
}
const PPPortInfo pp_info_unlocks_msg_update = { "unlocks_msg_update", 0x800F2718u, "", 'v', 32, pp_thunk_unlocks_msg_update, 'g' };
