/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : res_slot_type_init
 *   ROM addr : 0x800972C4   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_frame_sync/group.c (byte-matched; lock src/blob/groups/audio_frame_sync/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/res_slot_type_init.c (see docs/058). */
#include "pp_rt.h"

void pp_res_slot_type_init(s32 arg0);

/* res_slot_type_init @ 0x800972C4: mechanically ported by port.py */
void pp_res_slot_type_init(s32 arg0)
{
    {
        if (pp_st_s8(0x80156D38u + (u32)arg0 * 20u + 3 /*ResSlot.f3*/, pp_ld_s8(0x801234ACu + pp_ld_u8(0x80156D38u + (u32)arg0 * 20u + 6 /*ResSlot.type*/) * 1u)) != 0)
            {
                if (!(arg0 < pp_ld_u8(0x80140BDCu)))
                    {
                        pp_st_u8(0x80140BDCu, (u8)(arg0 + 1));
                    }
            }
    }
}

PPRet pp_thunk_res_slot_type_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_slot_type_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_type_init = { "res_slot_type_init", 0x800972C4u, "i", 'v', 32, pp_thunk_res_slot_type_init, 'g' };
