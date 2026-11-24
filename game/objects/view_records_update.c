/*
 * view_records_update — per-frame update of the per-view records.
 *
 * For each of the nplayers view records it saves the eye position as the mirror position, copies the orientation matrix to mirror_rot and negates
 * four of the copy's elements (1, 2, 3 and 6). While the state word walk_disable is 0 it also calls view_record_pos_to_player_node for that view.
 * After the loop it runs hud_icons_task and race_countdown_numbers_draw, passing whether the s16 at countdown_value is positive.
 *
 * ROM: 0x800B811C (256 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
void pp_hud_icons_task(void);
void mat3_copy(const f32 *src, f32 *dst);
void pp_race_countdown_numbers_draw(s32 show);
void view_record_pos_to_player_node(s32 player);

void pp_view_records_update(void);

void pp_view_records_update(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++) {
        View *v = &NAT_AT(views, i);

        v->mirror_x = v->eye[0];
        v->mirror_y = v->eye[1];
        v->mirror_z = v->eye[2];
        mat3_copy(&v->orientation[0], &v->mirror_rot[0]);
        v->mirror_rot[1] = -v->mirror_rot[1];
        v->mirror_rot[2] = -v->mirror_rot[2];
        v->mirror_rot[3] = -v->mirror_rot[3];
        v->mirror_rot[6] = -v->mirror_rot[6];
        if (walk_disable == 0)
            view_record_pos_to_player_node(i);
    }
    pp_hud_icons_task();
    pp_race_countdown_numbers_draw(countdown_value > 0);
}
