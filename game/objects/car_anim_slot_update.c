/*
 * car_anim_slot_update — per-frame visibility and scale of a car part model.
 *
 * With mode 0 the part's scene node is hidden and the record cleared. Otherwise the record (the car in its index, flags bit 0 selects the
 * side) looks up the car's side record; when its flag 16 is set the node is shown, its matrix reset to the identity, and its scale (the
 * middle diagonal element) set from the car's pose value (the stick x of its input record) times 8 (or -8 on the other side), at least
 * 2.0. Otherwise the node is hidden. Visibility is then set from the car flags (16 off, hidden byte) and, when it applies, the part's
 * quality detail and the top bit of the scene flags are set or cleared according to the view flag (car flag 8 or the invisible-car cheat).
 *
 * Native: the record is a CarSlot of the car (handle = scene node, index = car, cb = the callback word, flags), the side records are
 * slots 16 and 17 of the car's slot table, the pose a PlayerRec and the matrix an Xform. The nodes are shown and hidden through the
 * registry calls; the identity is copied by mat3_copy (a direct call) from the constant identity.
 *
 * ROM: 0x80091874 (636 bytes)
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "render/car_native.h"
s32 visual_part_show_set(const s16 *object, s32 show, s32 part);
void (mat3_copy)(const f32 *src, f32 *dst);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);

#undef car_anim_slot_update /* rom_calls.h: the registry call macro of this function */

/* the identity matrix (constant data of the ROM) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

void car_anim_slot_update(CarSlot *record, s16 mode);

void car_anim_slot_update(CarSlot *record, s16 mode)
{
    CarData *player;
    CarSlot *side_slot;
    Xform *pose;
    s32 car;
    s32 side;
    s32 view;
    s32 enabled;
    f32 scale;

    if (mode == 0) {
        if (record->handle >= 0)
            scene_node_hide(record->handle, 1, 15);
        record->cb = 0;
        record->handle = -1;
        return;
    }
    car = (s32)nat_idx(record->index, 6);
    player = &game_car[car];
    side = (record->flags & 1) ? 1 : 0;
    side_slot = &car_slot_table(car)[16 + side];
    if (side_slot->flags & 16) {
        scene_node_show(record->handle, 0, 15);
        pose = models[nat_idx(record->handle, 600)].obj;      /* the node's transform: an Xform of the pool */
        (mat3_copy)(identity, pose->m);
        if (side)
            scale = player->pl_input->sx * 8.0f;
        else
            scale = player->pl_input->sx * -8.0f;
        if (scale < 2.0f)
            scale = 2.0f;
        pose->m[4] = scale;
    } else {
        scene_node_hide(record->handle, 1, 15);
    }
    view = cheat_invisible_car != 0 || (player->flags & 8) != 0;
    enabled = (player->flags & 16) == 0 && player->hidden == 0;
    if (visual_part_show_set(&record->handle, enabled, -1)) {   /* part < 0: the whole visual */
        visual_part_show_set(&record->handle, player->render_state >= 2, (s32)player->view_slot);
        if (view)
            models[nat_idx(record->handle, 600)].flags ^= 2147483648u;
        else
            models[nat_idx(record->handle, 600)].flags &= 2147483647u;
    }
}

PPRet pp_thunk_car_anim_slot_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_anim_slot_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_anim_slot_update = { "car_anim_slot_update", 0x80091874u, "ii", 'v', 32, pp_thunk_car_anim_slot_update, 'g' };
