/*
 * car_part_texture_set — hides or retextures one part of a car model (the name does not
 * match).
 *
 * Despite the name nothing here stops a sound. `car` (0..3) picks the per-player
 * draw mask 1 << car (any other value leaves the mask unset), `part` and `car`
 * select the 64-byte entry (car * 13 + part) of the car model table at
 * 0x80139320, and `tex` is -1..10; any other value returns at once.
 * With tex == -1 the entry's scene node (+20) is hidden for that mask
 * (scene_node_hide). Otherwise the texture named by table 0x8011B438[tex] is
 * looked up in the resource banks, set on the node (scene_node_tex_set) and the
 * node is shown again for the mask (scene_node_show).
 *
 * ROM: 0x800B2658 (396 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "nat_frame.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

void pp_car_part_texture_set(s16 part, s16 car, s16 tex);

/* Hides (tex == -1) or retextures one part of a car model for the car's player mask. A car outside 0..3 left the mask unset in
 * the original (a stale local); here it is 0. */
void pp_car_part_texture_set(s16 part, s16 car, s16 tex)
{
    CarPartSlot *slot;
    u32 t;
    s16 mask = 0;
    if (tex < -1 || tex >= 11)
        return;
    switch ((s32)car) {
    case 0:
        mask = 1;
        break;
    case 1:
        mask = 2;
        break;
    case 2:
        mask = 4;
        break;
    case 3:
        mask = 8;
        break;
    }
    slot = &NAT_AT(car_part_slots, car * 13 + part);
    if (tex == -1) {
        scene_node_hide(slot->node, 0, (s32)mask);
    } else {
        t = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(arr_8011B438[tex]), &(s16){0}, 0, (s8)(lang.unk_0_0 - 1), 1));
        pp_scene_node_tex_set((s16)slot->node, t, -1);
        scene_node_show(slot->node, 0, (s32)mask);
    }
}

PPRet pp_thunk_car_part_texture_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_part_texture_set((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_part_texture_set = { "car_part_texture_set", 0x800B2658u, "iii", 'v', 32, pp_thunk_car_part_texture_set, 'g' };
