/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_byte71_set_sync
 *   ROM addr : 0x800CDA90   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_byte71_set_sync.c (byte-matched; lock src/blob/object_byte71_set_sync.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_byte71_set_sync.c (see docs/058). */
#include "pp_rt.h"

void pp_object_byte71_set_sync(u32 arg0, s32 arg1);

/* object_byte71_set_sync @ 0x800CDA90: mechanically ported by port.py */
void pp_object_byte71_set_sync(u32 arg0, s32 arg1)
{
    {
        u32 p;
        (p = (u32)(pp_ld_u32(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)(44) * 1u))))))))));
        if ((arg1 != ((s32)(pp_ld_u8((p + (u32)(71) * 1u))))))
            {
                pp_st_u8((p + (u32)(71) * 1u), ((u8)(arg1)));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)(8) * 1u))))))), pp_ai((u32)(((u32)((((u32)(pp_ld_u32(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)(44) * 1u))))))))) + (u32)(71) * 1u)))))), pp_ai((u32)(1)));
            }
    }
}

PPRet pp_thunk_object_byte71_set_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_byte71_set_sync((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_byte71_set_sync = { "object_byte71_set_sync", 0x800CDA90u, "ii", 'v', 32, pp_thunk_object_byte71_set_sync, 'g' };
