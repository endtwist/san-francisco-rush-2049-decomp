/*
 * object_rotate_by_velocity_update — effect-node callback that spins a model.
 *
 * With arg1 == 0 the node is freed. While 0x801170FC is 0 the model's angular
 * velocity (three floats at its +108) scaled by the frame time (0x8002EB94)
 * rotates the model's UV matrix (+20).
 *
 * ROM: 0x8010E694 (152 bytes)
 */
#include "pp_rt.h"

void pp_object_rotate_by_velocity_update(u32 arg0, s16 arg1);

/* object_rotate_by_velocity_update @ 0x8010E694 */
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
