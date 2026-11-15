/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_slot_clear
 *   ROM addr : 0x800C9334   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/resource_slot_clear/slots.c (byte-matched; lock src/blob/groups/resource_slot_clear/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_slot_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_resource_slot_clear(s32 id);

/* resource_slot_clear @ 0x800C9334: mechanically ported by port.py */
void pp_resource_slot_clear(s32 id)
{
    {
        if ((((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(id)), pp_ai((u32)(((s8)((-1))))))) < 0))
            {
                pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)(id)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)))))));
            }
    }
}

PPRet pp_thunk_resource_slot_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_slot_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_resource_slot_clear = { "resource_slot_clear", 0x800C9334u, "i", 'v', 32, pp_thunk_resource_slot_clear, 'g' };
