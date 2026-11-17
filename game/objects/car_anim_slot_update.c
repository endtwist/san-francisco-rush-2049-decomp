/*
 * car_anim_slot_update — per-frame visibility and scale of a car part model.
 *
 * With mode 0 the part's scene node is hidden and the record cleared. Otherwise
 * the record (player at +8, flags bit 1 selects the side) looks up the car's
 * side state; when its flag 16 is set the node is shown, its matrix reset to
 * the identity, and its scale (+16 of the pose) set from the car pose value
 * times 8 (or -8 on the other side), at least 2.0. Otherwise the node is
 * hidden. Visibility is then set from the car flags (16 off, disabled byte)
 * and, when it applies, the part's quality detail and the top bit of the scene
 * flags are set or cleared according to the view flag.
 *
 * ROM: 0x80091874 (636 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_car_anim_slot_update(u32 record, s16 mode);

/* car_anim_slot_update @ 0x80091874 */
void pp_car_anim_slot_update(u32 record, s16 mode)
{
    {
        u32 player;
        u32 pose;
        s32 side;
        s32 view;
        s32 enabled;
        f32 scale;
        if (mode == 0)
            {
                if (pp_ld_s16(record + 6 /*ModelObj.model*/) >= 0)
                    scene_node_hide(pp_ld_s16(record + 6 /*ModelObj.model*/), 1, 15);
                pp_st_u32(record + 20 /*ModelObj.active*/, 0);
                pp_st_s16(record + 6 /*ModelObj.model*/, -1);
                return;
            }
        player = 0x80152818u + (u32)pp_ld_s16(record + 8 /*ModelObj.player*/) * 952u;
        side = (pp_ld_u32(record + 12 /*ModelObj.flags*/) & 1) ? 1 : 0;
        if (pp_ld_u32(player + 668 /*Player952.side*/ + (u32)side * 24u + 0 /*Side24.flags*/) & 16)
            {
                scene_node_show(pp_ld_s16(record + 6 /*ModelObj.model*/), 0, 15);
                pose = pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(record + 6 /*ModelObj.model*/) * 68u + 8 /*Model68.pose*/);
                mat3_copy(0x8011418Cu, pose);
                if (side)
                    scale = pp_ld_f32(pp_ld_u32(player + 896 /*Player952.pose*/) + 0 /*Pose.values*/ + 4 * 4u) * 8.0f;
                else
                    scale = pp_ld_f32(pp_ld_u32(player + 896 /*Player952.pose*/) + 0 /*Pose.values*/ + 4 * 4u) * -8.0f;
                if (scale < 2.0f)
                    scale = 2.0f;
                pp_st_f32(pose + 0 /*Pose.values*/ + 4 * 4u, scale);
            }
        else
            scene_node_hide(pp_ld_s16(record + 6 /*ModelObj.model*/), 1, 15);
        view = pp_ld_s8(0x80140418u) != 0 || (pp_ld_u32(player + 232 /*Player952.flags*/) & 8) != 0;
        enabled = (pp_ld_u32(player + 232 /*Player952.flags*/) & 16) == 0 && pp_ld_s8(player + 863 /*Player952.disabled*/) == 0;
        if (visual_show_set(enabled, record))
            {
                visual_part_show_set(record, pp_ld_s8(player + 861 /*Player952.quality*/) >= 2, (s32)pp_ld_s8(player + 860 /*Player952.shift*/));
                if (view)
                    ({ u32 _t1 = 0x8012E700u + (u32)pp_ld_s16(record + 6 /*ModelObj.model*/) * 68u + 0 /*Model68.flags*/; pp_st_u32(_t1, pp_ld_u32(_t1) ^ 2147483648u); });
                else
                    ({ u32 _t2 = 0x8012E700u + (u32)pp_ld_s16(record + 6 /*ModelObj.model*/) * 68u + 0 /*Model68.flags*/; pp_st_u32(_t2, pp_ld_u32(_t2) & 2147483647u); });
            }
    }
}

PPRet pp_thunk_car_anim_slot_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_anim_slot_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_anim_slot_update = { "car_anim_slot_update", 0x80091874u, "ii", 'v', 32, pp_thunk_car_anim_slot_update, 'g' };
