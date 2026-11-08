/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_render_mode
 *   ROM addr : 0x800965BC   size: 284 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/slot_sound/entity_render_mode.c (byte-matched; lock src/blob/groups/slot_sound/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_render_mode.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_render_mode(s32 index);

/* entity_render_mode @ 0x800965BC: mechanically ported by port.py */
void pp_entity_render_mode(s32 index)
{
    {
        u32 m;
        s32 i;
        s32 j;
        s32 count;
        pp_call_v(0x80096288u, "iii", "func_80096288", 3, pp_ai((u32)(index)), pp_ai((u32)(1)), pp_ai((u32)(1)));
        if (pp_ld_s8(((0x80156D38u + (u32)(index) * 20u) + 3 /*ResSlot.loaded*/)))
            {
                if ((((s32)(pp_ld_u8(((0x80156D38u + (u32)(index) * 20u) + 4 /*ResSlot.mode*/)))) != ((((s32)(pp_ld_s8(0x80140A04u))) != 0))))
                    {
                        (m = (u32)(pp_ld_u32(((0x801161F4u + (u32)(index) * 8u) + 0 /*.models*/))));
                        (count = (s32)(pp_ld_s32(((0x801161F4u + (u32)(index) * 8u) + 4 /*.count*/))));
                        for ((i = (s32)(0)); (i < count); (i++))
                            {
                                for ((j = (s32)(0)); (j < 4); (j++))
                                    {
                                        if (pp_ld_u32((((m + 24 /*.part*/) + (u32)(j) * 16u) + 8 /*.dl*/)))
                                            {
                                                pp_call_v(0x800963E8u, "iiiii", "display_list_traverse", 5, pp_ai((u32)(pp_ld_u32((((m + 24 /*.part*/) + (u32)(j) * 16u) + 8 /*.dl*/)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(2)), pp_ai((u32)(0x8008AD6Cu)));
                                            }
                                    }
                                ({ u32 _o = m; m += 88u; _o; });
                            }
                        pp_st_u8(((0x80156D38u + (u32)(index) * 20u) + 4 /*ResSlot.mode*/), ((u8)(((((s32)(pp_ld_s8(0x80140A04u))) != 0)))));
                    }
            }
    }
}

PPRet pp_thunk_entity_render_mode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_render_mode((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_entity_render_mode = { "entity_render_mode", 0x800965BCu, "i", 'v', 32, pp_thunk_entity_render_mode, 'g' };
