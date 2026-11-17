/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : profile_options_sync
 *   ROM addr : 0x800B4DA4   size: 196 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B4DA4.c (byte-matched; lock src/blob/func_800B4DA4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_options_sync.c (see docs/058). */
#include "pp_rt.h"

void pp_profile_options_sync(s32 arg0);

/* profile_options_sync @ 0x800B4DA4: mechanically ported by port.py */
void pp_profile_options_sync(s32 arg0)
{
    {
        s32 i;
        if (pp_ld_s8(0x80117428u) == 0)
            {
                pp_st_s8(0x80117428u, 1);
                for (i = 0; i < 21; i++)
                    {
                        pp_st_s8(0x80146108u + (u32)i * 1u, (s8)(s32)pp_call_i(0x800B4B94u, "ii", "profile_option_get", 2, pp_ai((u32)arg0), pp_ai((u32)(i & 255))));
                    }
                (s32)pp_call_i(0x80001F2Cu, "ii", "update_viewport", 2, pp_ai((u32)pp_ld_s8(0x80146108u + 19 * 1u)), pp_ai((u32)pp_ld_s8(0x80146108u + 20 * 1u)));
                return;
            }
        for (i = 0; i < 21; i++)
            {
                (s32)pp_call_i(0x800B4818u, "iii", "profile_option_set", 3, pp_ai((u32)arg0), pp_ai((u32)(i & 255)), pp_ai((u32)(s32)pp_ld_s8(0x80146108u + (u32)i * 1u)));
            }
    }
}

PPRet pp_thunk_profile_options_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_options_sync((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_options_sync = { "profile_options_sync", 0x800B4DA4u, "i", 'v', 32, pp_thunk_profile_options_sync, 'g' };
