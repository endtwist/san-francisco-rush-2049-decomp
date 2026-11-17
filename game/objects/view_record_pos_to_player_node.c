/*
 * view_record_pos_to_player_node — copies a view's x and z position to its linked object.
 *
 * If the pointer in slot arg0 of the table at 0x80124FD0 is non-null, the x
 * (+36) and z (+44) floats of view record arg0 (0x80150B70 + 152 * arg0) are
 * copied into that object at the same offsets.
 *
 * ROM: 0x800B80C8 (84 bytes)
 */
#include "pp_rt.h"

void pp_view_record_pos_to_player_node(s32 arg0);

/* view_record_pos_to_player_node @ 0x800B80C8 */
void pp_view_record_pos_to_player_node(s32 arg0)
{
    {
        u32 temp_v0;
        s32 temp_v1;
        u32 temp_a1;
        temp_v0 = 0x80124FD0u + (u32)arg0 * 4u;
        temp_v1 = pp_ld_s32(temp_v0);
        if (temp_v1 != 0)
            {
                temp_a1 = (u32)(arg0 * 152) * 1u + 0x80150B70u;
                pp_st_f32((u32)temp_v1 + 36 * 1u, pp_ld_f32(temp_a1 + 36 * 1u));
                pp_st_f32((u32)pp_ld_s32(temp_v0) + 44 * 1u, pp_ld_f32(temp_a1 + 44 * 1u));
            }
    }
}

PPRet pp_thunk_view_record_pos_to_player_node(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_record_pos_to_player_node((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view_record_pos_to_player_node = { "view_record_pos_to_player_node", 0x800B80C8u, "i", 'v', 32, pp_thunk_view_record_pos_to_player_node, 'g' };
