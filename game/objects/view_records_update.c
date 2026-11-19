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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_view_records_update(void);

void pp_view_records_update(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++) {
        View *v = &NAT_AT(views, i);

        v->mirror_x = v->pos_24[0];
        v->mirror_y = v->pos_24[1];
        v->mirror_z = v->pos_24[2];
        mat3_copy(nat_map_n64(&v->rot_0[0]), nat_map_n64(&v->rot_30[0]));
        v->rot_30[1] = -v->rot_30[1];
        v->rot_30[2] = -v->rot_30[2];
        v->rot_30[3] = -v->rot_30[3];
        v->rot_30[6] = -v->rot_30[6];
        if (walk_disable == 0)
            view_record_pos_to_player_node(i);
    }
    hud_icons_task();
    race_countdown_numbers_draw(unk_80152032 > 0);
}

PPRet pp_thunk_view_records_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_records_update();
    return r;
}
const PPPortInfo pp_info_view_records_update = { "view_records_update", 0x800B811Cu, "", 'v', 32, pp_thunk_view_records_update, 'g' };
