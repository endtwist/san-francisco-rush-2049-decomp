/*
 * view_records_update — per-frame update of the per-view records.
 *
 * For each view record (152 bytes at 0x80150B70, count in the s16 at
 * 0x80151AD0) it saves the position (+36..+44) as the previous position
 * (+84..+92), copies the 3x3 matrix at +0 to +48 and negates four of the copy's
 * elements (+52, +56, +60, +72). While the state word 0x801170FC is 0 it also
 * calls view_record_pos_to_player_node for that view. After the loop it runs
 * hud_icons_task and race_countdown_numbers_draw, passing whether the s16 at 0x80152032
 * is positive.
 *
 * ROM: 0x800B811C (256 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_view_records_update(void);

/* view_records_update @ 0x800B811C */
void pp_view_records_update(void)
{
    {
        s32 i;
        u32 e;
        u32 b;
        for (i = 0; i < (s16)pp_ld_u16(0x80151AD0u); i++)
            {
                e = 0x80150B70u + (u32)i * 152u;
                b = 0x80150BA0u + (u32)i * 152u;
                STR(View, e, mirror_x, pp_ld_f32(e + 36 /*.f24*/));
                STR(View, e, mirror_y, pp_ld_f32(e + 40 /*.f28*/));
                STR(View, e, mirror_z, pp_ld_f32(e + 44 /*.f2C*/));
                mat3_copy(e, b);
                STR(View, e, flip_x, -LDR(View, e, flip_x));
                STR(View, e, flip_y, -LDR(View, e, flip_y));
                STR(View, e, flip_z, -LDR(View, e, flip_z));
                pp_st_f32(e + 72 /*.f48*/, -pp_ld_f32(e + 72 /*.f48*/));
                if (LD(walk_disable) == 0)
                    {
                        view_record_pos_to_player_node(i);
                    }
            }
        hud_icons_task();
        race_countdown_numbers_draw(pp_ld_s16(0x80152032u) > 0);
    }
}

PPRet pp_thunk_view_records_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_records_update();
    return r;
}
const PPPortInfo pp_info_view_records_update = { "view_records_update", 0x800B811Cu, "", 'v', 32, pp_thunk_view_records_update, 'g' };
