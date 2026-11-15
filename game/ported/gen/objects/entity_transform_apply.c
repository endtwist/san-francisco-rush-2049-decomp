/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_transform_apply
 *   ROM addr : 0x8009079C   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/entity_transform_apply.c (byte-matched; lock src/blob/entity_transform_apply.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_transform_apply.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_transform_apply(u32 node, s32 unlink);

/* entity_transform_apply @ 0x8009079C: mechanically ported by port.py */
void pp_entity_transform_apply(u32 node, s32 unlink)
{
    {
        u32 previous;
        u32 current;
        if ((((s32)(pp_ld_s16((node + 6 /*Node.handle*/)))) >= 0))
            pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(((s32)(pp_ld_s16((node + 6 /*Node.handle*/)))))), pp_ai((u32)(1)), pp_ai((u32)(((u32)(15)))));
        pp_st_s32((node + 20 /*Node.state*/), 0);
        pp_st_s16((node + 6 /*Node.handle*/), ((s16)((-1))));
        if (unlink)
            {
                (current = (u32)(pp_ld_u32(0x801391F0u)));
                if ((node == current))
                    pp_st_u32(0x801391F0u, pp_ld_u32((current + 0 /*Node.next*/)));
                else
                    {
                        (previous = (u32)(current));
                        while ((current && ((((current = (u32)(pp_ld_u32((current + 0 /*Node.next*/))))), (node != current)))))
                            {
                                (previous = (u32)(current));
                            }
                        if ((previous && (pp_ld_u32((previous + 0 /*Node.next*/)) == node)))
                            pp_st_u32((previous + 0 /*Node.next*/), pp_ld_u32((node + 0 /*Node.next*/)));
                    }
            }
        pp_st_u32((node + 0 /*Node.next*/), pp_ld_u32(0x801392C8u));
        ({ u32 _t1 = 0x8012E66Cu; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o - 1); pp_st_s16(_t1, _n); _o; });
        pp_st_u32(0x801392C8u, node);
        if ((((s32)(pp_ld_s16(0x8012E678u))) < ((s32)(pp_ld_s16(0x8012E66Cu)))))
            pp_st_s16(0x8012E678u, pp_ld_s16(0x8012E66Cu));
    }
}

PPRet pp_thunk_entity_transform_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_transform_apply((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_transform_apply = { "entity_transform_apply", 0x8009079Cu, "ii", 'v', 32, pp_thunk_entity_transform_apply, 'g' };
