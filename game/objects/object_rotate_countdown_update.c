/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_rotate_countdown_update
 *   ROM addr : 0x8010E828   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E828.c (byte-matched; lock src/blob/func_8010E828.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/object_rotate_countdown_update.c (see docs/058). */
#include "pp_rt.h"

void pp_object_rotate_countdown_update(u32 arg0, s16 arg1);

/* object_rotate_countdown_update @ 0x8010E828: mechanically ported by port.py */
void pp_object_rotate_countdown_update(u32 arg0, s16 arg1)
{
    {
        u32 new_var;
        s32 new_var2;
        u32 sp1C;
        s16 var_v1;
        u32 temp_v0;
        if (arg1 == 0)
            {
                (s32)pp_call_i(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(arg0), pp_ai(1));
            }
        if (pp_ld_s32(0x801170FCu) == 0)
            {
                new_var = pp_ld_u32(arg0 + 12 * 1u);
                temp_v0 = new_var;
                new_var2 = pp_ld_s32(temp_v0 + 108 * 1u);
                var_v1 = pp_ld_s16(temp_v0 + 90 * 1u);
                if (var_v1 != 0)
                    {
                        pp_st_s16(temp_v0 + 90 * 1u, (s16)(var_v1 - 1));
                        sp1C = temp_v0;
                        (s32)pp_call_i(0x800D03DCu, "ii", "rotateuv", 2, pp_ai((u32)new_var2), pp_ai(temp_v0 + 20 * 1u));
                        var_v1 = pp_ld_s16(temp_v0 + 90 * 1u);
                    }
                if (var_v1 == 0)
                    {
                        (s32)pp_call_i(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(arg0), pp_ai(1));
                    }
            }
    }
}

PPRet pp_thunk_object_rotate_countdown_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_rotate_countdown_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_rotate_countdown_update = { "object_rotate_countdown_update", 0x8010E828u, "ii", 'v', 32, pp_thunk_object_rotate_countdown_update, 'g' };
