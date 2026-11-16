/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : input_status_update
 *   ROM addr : 0x80094DB0   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/input_status_update.c (byte-matched; lock src/blob/input_status_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/input_status_update.c (see docs/058). */
#include "pp_rt.h"

void pp_input_status_update(s32 arg0, s32 arg1, s32 arg2, u16 arg3);

/* input_status_update @ 0x80094DB0: mechanically ported by port.py */
void pp_input_status_update(s32 arg0, s32 arg1, s32 arg2, u16 arg3)
{
    {
        u32 temp_v0;
        s16 temp_t6;
        (temp_v0 = (u32)(((0x80140BF0u) + (u32)(arg0) * 32u)));
        (temp_t6 = (s16)(((s16)((((s32)(arg3)) & 65535)))));
        if ((((s32)((((s8)(pp_ld_u8((temp_v0 + 22 /*PadConfig_s.unk16*/))))))) != 2))
            {
                pp_st_u8((temp_v0 + 22 /*PadConfig_s.unk16*/), ((u8)((arg1 != 0))));
                if ((arg2 >= 0))
                    {
                        pp_st_u8((temp_v0 + 20 /*PadConfig_s.unk14*/), ((u8)(arg2)));
                    }
                if ((((s32)(arg3)) != 65535))
                    {
                        pp_st_s16((temp_v0 + 14 /*PadConfig_s.unkE*/), temp_t6);
                    }
            }
    }
}

PPRet pp_thunk_input_status_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_status_update((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_input_status_update = { "input_status_update", 0x80094DB0u, "iiii", 'v', 32, pp_thunk_input_status_update, 'g' };
