/*
 * car_model_build — builds the model instances of one car.
 *
 * Creates the car's model instances through the model creator at ROM
 * 0x800AF5E0: a root, a secondary part and the body (resource ids from
 * the table at 0x801427C0, three per car), then four detail parts and,
 * when mode is non-zero, five more (resources 0x801428F8 / 0x80142944).
 * Sets the body and detail textures (tables at 0x80151AE8, 0x8011ADC0,
 * 0x80143F74, 0x80143FA8) and the model's two texture words. In mode 0
 * the extra five detail handles are set to -1. In a non-zero mode it also
 * sets the player record's colour (255) and texture words, and makes a
 * call (ROM 0x800B10D4) with the car's tune, variant and style bytes.
 * Finishes with car_parts_color_set (ROM 0x80092FE0) using 0x8011AE58.
 *
 * ROM: 0x800B15B4 (1428 bytes)
 *
 * Native: the model ids at 0x801428F8 and 0x80142944 are entries 156 and 194 of the id table texframes (the same words as the resource ids at 0x801427C0).
 * The car's instances are a CarPartSlot (root, body_10 = the secondary part, node = the body, details_1C_[9]); a handle word's low
 * halfword is the scene node id the texture calls take. The per-track texture word table (venue_ptr_table) names a word of the rodata by address
 * (read with nat_peek_u32, as car_draw_cb.c reads the palette table).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
void car_parts_color_set(s16 idx, const u32 *color);
s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);   /* render/scene_node_tex_set.c */
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third);

void pp_car_model_build(s16 index, s16 palette, s32 mode);

void pp_car_model_build(s16 index, s16 palette, s32 mode)
{
    s32 offset;
    u32 base;
    s16 resource_index;
    CarPartSlot *slot;
    u16 texture;
    ModelRec *model;
    u32 flags;
    s32 variant;
    s32 car;
    s32 k;
    offset = num_humans == 1 || mode == 0 ? 0 : 5;
    base = (u32)((!mode ? 262148 : 0) | 8192);
    resource_index = (s16)(index * 3);
    slot = &NAT_AT(car_part_slots, index);
    slot->model_nodes[0] = scene_node_create_owned(NAT_AT(texframes, resource_index + 0).res_id, palette, (s16)-1, base | 24, index, 0, mode);
    slot->companion_node_a = scene_node_create_owned(NAT_AT(texframes, resource_index + 1).res_id, palette, (s16)slot->model_nodes[0], base | 128, index, (s16)-1, mode);
    slot->node = scene_node_create_owned(NAT_AT(texframes, resource_index + 2).res_id, palette, (s16)slot->model_nodes[0], base | 2637952, index, (s16)-1, mode);
    texture = NAT_AT(effect_texture_ids, 9);   /* the texture index word of the model file, the tenth halfword of the table */
    pp_scene_node_tex_set((s16)slot->node, &NAT_AT(texture_tabs, texture >> 10).first[texture & 1023], -1);
    model = &NAT_AT(models, (s16)slot->node);
    if (!mode) {
        model->v3C = car_default_color.rgba;
        model->texture1 = car_default_color.rgba;
    } else {
        model->v3C = NAT_AT(track_car_body_colors, track_index).first;
        model->texture1 = NAT_AT(track_car_body_colors, track_index).second;
    }
    if (!mode) {
        flags = (u32)(offset | 262144 | 8196 | 8192);
    } else {
        variant = num_humans == 1 ? 0 : 5;
        flags = (u32)(variant | offset | 8192);
    }
    for (k = 0; k < 4; k++)
        slot->details_1C_[k] = scene_node_create_owned(NAT_AT(texframes, 156).res_id, palette, (s16)slot->model_nodes[0], flags, index, 3 + k, mode);
    if (expansion_pak || track_index >= 6) {
        car = index % 13;
        variant = NAT_AT(slots, car).kind == 6 ? car + 1 : 0;
        pp_scene_node_tex_set((s16)slot->details_1C_[0], (NlTexture *)NAT_AT(texdef_ref, 3 + NAT_AT(car_tex_index, variant * 13 + car)).def, -1);
    } else {
        pp_scene_node_tex_set((s16)slot->details_1C_[0], (NlTexture *)NAT_AT(texdef_ref, 16).def, -1);
    }
    if (mode) {
        for (k = 4; k < 9; k++)
            slot->details_1C_[k] = scene_node_create_owned(NAT_AT(texframes, 194).res_id, palette, (s16)slot->model_nodes[0], 3840, index, 3 + k, mode);
    } else {
        for (k = 4; k < 9; k++)
            slot->details_1C_[k] = -1;
    }
    if (mode) {
        CarData *state = &NAT_AT(game_car, index);
        u32 values;
        Car *vehicle = &NAT_AT(cars, index);
        state->color = 255;
        values = NAT_AT(venue_ptr_table, track_index);
        state->texture0 = (u32)(s32)nat_peek_u32(values);
        state->texture1 = (u32)(s32)nat_peek_u32(values);
        pp_car_paint_palette_build(index, NAT_AT(slots, index).model, (u8)vehicle->tune, (u8)vehicle->variant, (u8)vehicle->style);
    }
    car_parts_color_set(index, &car_default_color);
}

PPRet pp_thunk_car_model_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_build((s16)a[0].v.i, (s16)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_build = { "car_model_build", 0x800B15B4u, "iii", 'v', 32, pp_thunk_car_model_build, 'g' };
