/*
 * car_parts_color_set — gives six scene entries of a car the same colour word.
 *
 * The car's player record (car_part_slots[idx]) holds six scene object ids (at
 * +2, +18, +30, +34, +38, +42); the u32 read from val is stored in field +0x3C
 * of each object's entry in the scene-node pool.
 *
 * ROM: 0x80092FE0 (188 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "thunk_words.h"

void car_parts_color_set(s16 idx, const u32 *color);

/* Stores the colour word *color in the scene nodes of the six parts of car `idx`: their ids are the low halves of six words of the car's player
 * record (arr_80139320: +2, +18, +30, +34, +38, +42). The colour is read once per node, as the original does (a node's colour word could be it). */
void car_parts_color_set(s16 idx, const u32 *color)
{
    const CarPartSlot *rec = &NAT_AT(car_part_slots, idx);
    s16 ids[6];
    s32 k;

    ids[0] = (s16)rec->model_nodes[0];
    ids[1] = (s16)rec->companion_node_a;
    for (k = 0; k < 4; k++)
        ids[2 + k] = (s16)rec->details_1C_[k];
    for (k = 0; k < 6; k++)
        SCENE_NODE(ids[k]).v3C = *color;
}

PPRet pp_thunk_car_parts_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkWords value;

    car_parts_color_set((s16)a[0].v.i, (const u32 *)thunk_words_load(&value, a[1].v.i, 1));
    return r;
}
const PPPortInfo pp_info_car_parts_color_set = { "car_parts_color_set", 0x80092FE0u, "ii", 'v', 32, pp_thunk_car_parts_color_set, 'g' };
