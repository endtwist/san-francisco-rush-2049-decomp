/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : osScAddClient   (libultra sched osScAddClient)
 *   ROM addr : 0x800005D4   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_1050_sdk.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

void pp_osScAddClient(u32 scheduler, u32 client, u32 queue);

/* osScAddClient @ 0x800005D4: mechanically ported by port.py */
void pp_osScAddClient(u32 scheduler, u32 client, u32 queue)
{
    {
        u32 mask;
        (mask = (u32)(pp_call_i(0x800071D0u, "i", "osSetGlobalIntMask", 1, pp_ai((u32)(((u32)(1)))))));
        pp_st_u32((client + 4 /*OSScClient_s.msgQueue*/), queue);
        pp_st_u32((client + 0 /*OSScClient_s.next*/), pp_ld_u32((scheduler + 608 /*.clientList*/)));
        pp_st_u32((scheduler + 608 /*.clientList*/), client);
        pp_call_i(0x800071D0u, "i", "osSetGlobalIntMask", 1, pp_ai((u32)(mask)));
    }
}

PPRet pp_thunk_osScAddClient(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_osScAddClient((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_osScAddClient = { "osScAddClient", 0x800005D4u, "iii", 'v', 32, pp_thunk_osScAddClient, 'g' };
