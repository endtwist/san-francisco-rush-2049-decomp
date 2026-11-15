/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : entity_spawn_callback
 *   ROM addr : 0x80090088   size: 416 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/entity_spawn_callback.c (byte-matched; lock src/blob/entity_spawn_callback.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/entity_spawn_callback.c (see docs/058). */
#include "pp_rt.h"

void pp_entity_spawn_callback(s16 idx, s32 freeChildren, s32 freeSiblings);

/* entity_spawn_callback @ 0x80090088: mechanically ported by port.py */
void pp_entity_spawn_callback(s16 idx, s32 freeChildren, s32 freeSiblings)
{
    {
        u32 n;
        /* if (0) block dropped */
        if (freeSiblings)
            {
                (n = (u32)((0x8012E700u + (u32)(idx) * 68u)));
                if ((((s32)(pp_ld_s16((n + 24 /*Node.sibling*/)))) >= 0))
                    {
                        pp_entity_spawn_callback(pp_ld_s16((n + 24 /*Node.sibling*/)), 1, 1);
                        pp_st_s16((n + 24 /*Node.sibling*/), ((s16)((-1))));
                    }
            }
        (n = (u32)((0x8012E700u + (u32)(idx) * 68u)));
        if (freeChildren)
            {
                if ((((s32)(pp_ld_s16((n + 22 /*Node.child*/)))) >= 0))
                    {
                        pp_entity_spawn_callback(pp_ld_s16((n + 22 /*Node.child*/)), 1, 1);
                        pp_st_s16((n + 22 /*Node.child*/), ((s16)((-1))));
                    }
            }
        (freeChildren = (s32)(((s32)(((s16)pp_call_i(0x8009002Cu, "i", "func_8009002C", 1, pp_ai((u32)(idx))))))));
        if ((freeChildren >= 0))
            {
                pp_st_s16(((0x8012E700u + (u32)(freeChildren) * 68u) + 22 /*Node.child*/), pp_ld_s16((n + 24 /*Node.sibling*/)));
            }
        else
            if ((((s32)(idx)) == ((s32)(pp_ld_s16(0x8015B254u)))))
                {
                    pp_st_s16(0x8015B254u, pp_ld_s16((n + 24 /*Node.sibling*/)));
                }
            else
                {
                    (freeChildren = (s32)(((s32)(((s16)pp_call_i(0x8008FFD0u, "i", "func_8008FFD0", 1, pp_ai((u32)(idx))))))));
                    if ((freeChildren >= 0))
                        {
                            pp_st_s16(((0x8012E700u + (u32)(freeChildren) * 68u) + 24 /*Node.sibling*/), pp_ld_s16((n + 24 /*Node.sibling*/)));
                        }
                }
        pp_st_u16((n + 20 /*Node.id*/), ((u16)(65535)));
        pp_st_s16((n + 22 /*Node.child*/), ((s16)((-1))));
        pp_st_s16((n + 24 /*Node.sibling*/), ((s16)((-1))));
        if (((((s32)(idx)) + 1) == pp_ld_s32(0x80156990u)))
            {
                do
                    {
                        ({ u32 _t1 = 0x80156990u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o - 1); pp_st_s32(_t1, _n); _o; });
                    }
                while (((((s32)(pp_ld_u16(((0x8012E700u + (u32)((pp_ld_s32(0x80156990u) - 1)) * 68u) + 20 /*Node.id*/)))) == 65535) && (pp_ld_s32(0x80156990u) > 0)));
            }
    }
}

PPRet pp_thunk_entity_spawn_callback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_spawn_callback((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_entity_spawn_callback = { "entity_spawn_callback", 0x80090088u, "iii", 'v', 32, pp_thunk_entity_spawn_callback, 'g' };
