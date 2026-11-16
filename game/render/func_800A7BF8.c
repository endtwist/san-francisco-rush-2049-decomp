/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7BF8
 *   ROM addr : 0x800A7BF8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A7BF8.c (byte-matched; lock src/blob/func_800A7BF8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A7BF8.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800A7BF8(s16 child);

/* func_800A7BF8 @ 0x800A7BF8: mechanically ported by port.py */
s16 pp_func_800A7BF8(s16 child)
{
    {
        s32 i;
        s16 search_key;
        s32 next;
        s16 first_child;
        s16 sibling;
        u32 record;
        (i = (s32)(0));
        if ((pp_ld_s32(0x80156990u) > 0))
            {
                (search_key = (s16)(child));
                do
                    {
                        (record = (u32)((0x8012E700u + (u32)(i) * 68u)));
                        (first_child = (s16)(pp_ld_s16((record + 22 /*SceneRecord.child*/))));
                        if ((((s32)(search_key)) == ((s32)(first_child))))
                            return ((s16)(i));
                        (next = (s32)(((s32)(first_child))));
                        if ((((s32)(first_child)) != (-1)))
                            {
                                do
                                    {
                                        (sibling = (s16)(pp_ld_s16(((0x8012E700u + (u32)(next) * 68u) + 24 /*SceneRecord.sibling*/))));
                                        if ((((s32)(search_key)) == ((s32)(sibling))))
                                            return ((s16)(i));
                                        (next = (s32)(((s32)(sibling))));
                                    }
                                while ((((s32)(sibling)) != (-1)));
                            }
                        (i++);
                    }
                while ((i < pp_ld_s32(0x80156990u)));
            }
        return ((s16)((-1)));
    }
}

PPRet pp_thunk_func_800A7BF8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A7BF8((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7BF8 = { "func_800A7BF8", 0x800A7BF8u, "i", 'i', 16, pp_thunk_func_800A7BF8, 'g' };
