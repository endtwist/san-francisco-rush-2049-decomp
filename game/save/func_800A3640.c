/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800A3640
 *   ROM addr : 0x800A3640   size: 204 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w8b/func_800A3640/b1.c:func_800A3640 (provisional candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800A3640.c. */
#include "pp_rt.h"

void pp_func_800A3640(s32 index);

/* func_800A3640 @ 0x800A3640: mechanically ported by port.py */
void pp_func_800A3640(s32 index)
{
    {
        u32 handle;
        u32 next;
        u32 object;
        u32 allocation;
        (handle = (u32)(pp_ld_u32(((0x80144D60u + (u32)(index) * 16u) + 8 /*List.head*/))));
        while ((handle != ((u32)(0))))
            {
                (object = (u32)(pp_ld_u32((handle + 0 /*Handle.object*/))));
                (next = (u32)(pp_ld_u32((object + 0 /*Object.next*/))));
                if ((pp_ld_u32((object + 8 /*Object.func*/)) != ((u32)(0))))
                    {
                        pp_call_v((u32)(pp_ld_u32((object + 8 /*Object.func*/))), "i", "indirect", 1, pp_ai((u32)(handle)));
                    }
                (allocation = (u32)(pp_ld_u32((object + 72 /*Object.allocation*/))));
                if ((allocation != ((u32)(0))))
                    {
                        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(allocation)), pp_ai((u32)(0)));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                        pp_st_u32((object + 72 /*Object.allocation*/), ((u32)(0)));
                    }
                pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)((0x80144D60u + (u32)(pp_ld_u8((pp_ld_u32((handle + 0 /*Handle.object*/)) + 16 /*Object.list*/))) * 16u))), pp_ai((u32)(handle)));
                pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x801460E0u)), pp_ai((u32)(handle)), pp_ai((u32)(pp_ld_u32((0x801460E0u + 8 /*List.head*/)))));
                (handle = (u32)(next));
            }
    }
}

PPRet pp_thunk_func_800A3640(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A3640((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A3640 = { "func_800A3640", 0x800A3640u, "i", 'v', 32, pp_thunk_func_800A3640, 'g' };
