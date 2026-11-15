/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : visual_objects_update
 *   ROM addr : 0x800B55FC   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/visual_objects_update.c (byte-matched; lock src/blob/visual_objects_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/visual_objects_update.c (see docs/058). */
#include "pp_rt.h"

void pp_visual_objects_update(s32 action);

/* visual_objects_update @ 0x800B55FC: mechanically ported by port.py */
void pp_visual_objects_update(s32 action)
{
    {
        s32 i;
        u32 node;
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                for ((node = (u32)(pp_ld_u32(((0x80144D60u + (u32)(i) * 16u) + 8 /*VisualList.head*/)))); node; (node = (u32)(pp_ld_u32((pp_ld_u32((node + 0 /*VisualNode.body*/)) + 0 /*VisualBody.next*/)))))
                    {
                        if (pp_ld_u32((pp_ld_u32((node + 0 /*VisualNode.body*/)) + 72 /*VisualBody.enabled*/)))
                            {
                                ((s32)pp_call_i(0x800A2378u, "ii", "MaxPathZeroControls", 2, pp_ai((u32)(node)), pp_ai((u32)(action))));
                            }
                    }
            }
    }
}

PPRet pp_thunk_visual_objects_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_visual_objects_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_visual_objects_update = { "visual_objects_update", 0x800B55FCu, "i", 'v', 32, pp_thunk_visual_objects_update, 'g' };
