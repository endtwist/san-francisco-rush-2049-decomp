/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_rotate_by_velocity_update
 *   ROM addr : 0x8010E694   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E694.c (byte-matched; lock src/blob/func_8010E694.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/object_rotate_by_velocity_update.c (see docs/058). */
#include "pp_rt.h"

void pp_object_rotate_by_velocity_update(u32 arg0, s16 arg1);

/* object_rotate_by_velocity_update @ 0x8010E694: mechanically ported by port.py */
void pp_object_rotate_by_velocity_update(u32 arg0, s16 arg1)
{
    PP_FRAME(_fp, 16);
    {
        u32 temp_v0;
        u32 temp_v1;
        s32 reserved;
        if (arg1 == 0)
            {
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(arg0), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu) == 0)
            {
                temp_v1 = pp_ld_u32(arg0 + 12 * 1u);
                temp_v0 = pp_ld_u32(temp_v1 + 108 * 1u);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(temp_v0 + 0 * 1u) * pp_ld_f32(0x8002EB94u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(temp_v0 + 4 * 1u) * pp_ld_f32(0x8002EB94u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(temp_v0 + 8 * 1u) * pp_ld_f32(0x8002EB94u));
                pp_call_v(0x800D03DCu, "ii", "rotateuv", 2, pp_ai(_fp + 0), pp_ai(temp_v1 + 20 * 1u));
            }
    }
}

PPRet pp_thunk_object_rotate_by_velocity_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_rotate_by_velocity_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_rotate_by_velocity_update = { "object_rotate_by_velocity_update", 0x8010E694u, "ii", 'v', 32, pp_thunk_object_rotate_by_velocity_update, 'g' };
