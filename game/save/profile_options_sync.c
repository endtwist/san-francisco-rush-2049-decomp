/*
 * profile_options_sync — copies the 21 general options between profile and RAM.
 *
 * Takes a profile handle. The first call after boot (flag byte 0x80117428 is 0)
 * sets the flag, loads the 21 general options from the profile into the live array
 * at 0x80146108 with profile_option_get, then calls update_viewport with options
 * 19 and 20 and returns. Every later call writes the live array back into the
 * profile with profile_option_set.
 *
 * ROM: 0x800B4DA4 (196 bytes)
 */
#include "pp_rt.h"

void pp_profile_options_sync(s32 arg0);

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
