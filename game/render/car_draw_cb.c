/*
 * car_draw_cb — update callback of a car body's scene object (alive == 0 hides it).
 *
 * ent is the visual slot (a CarSlot: scene object in the handle, car index in the index). With alive 0 it hides the object and clears the
 * callback and object id. Otherwise it mixes the body colour from four palette entries picked by the 5-bit fields of the car's four sound-flag
 * words (blended towards another palette entry once the wheel gap value passes 20), steps the car's alpha (color word) by 25 towards 255, or
 * towards 0 while the car is in a tunnel, and writes the colours to the object's entry and to the six parts through car_parts_color_set. It
 * then chooses the texture (car_model_texture_get, or the alternate when the car's hidden byte is set and the debug flag 0x100 is on, or the
 * fixed one for a hulk), shows or hides the two companion scene objects (body_10 and node of the player's part-slot record) according to game
 * mode, player count and the car's render state, and sets or toggles the translucency flag (bit 31) of the object.
 *
 * The palette of the track is a table of 26 colour words (venue_palettes) that venue_ptr_table names; the
 * colour words are locals; the scene-node, part and colour callees are direct calls (the visual record the part call takes is the slot, its
 * scene-node handle member); the car-mines texture name is built as bytes from the words of the name table and passed to the typed
 * pp_res_record_find_by_name.
 *
 * ROM: 0x80093B20 (3280 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "scene_native.h"

void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
void pp_car_exhaust_flames_update(s16 idx, s32 hidden);
void car_parts_color_set(s16 idx, const u32 *color);
u16 car_model_texture_get(s16 car, u8 part);
s32 visual_part_show_set(const s16 *object, s32 show, s32 part);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);   /* frontend/res_record_find_by_name.c */

/* The name of the car-mines texture: the game keeps it as the big-endian words of the name table from word 35 on; here its bytes in order, ended
 * by the first zero byte or after 16 bytes (the length the lookup copies). */
static void mines_texture_name(u8 *dst)
{
    const u32 *words = car_texture_name_words;
    u32 count = sizeof car_texture_name_words / sizeof *words;
    u32 i;

    for (i = 0; i < 16; i++) {
        u32 w = 35 + i / 4;

        dst[i] = w < count ? (u8)(words[w] >> (24 - 8 * (i % 4))) : 0;
        if (dst[i] == 0)
            return;
    }
    dst[16] = 0;
}

/* a byte (0 the most significant) of a colour word */
static u32 color_byte(u32 word, s32 k)
{
    return (word >> (24 - 8 * k)) & 0xFFu;
}

/* The palette entry (a colour word) the 5-bit field of a sound-flag word picks. The field can name 32 words, but a palette has 26. The writers of
 * the sound-flag words keep it below 26: the only non-zero writer is phys_wheel_force (physics/pa_wheel_force.c), which stores the cnt halfword of
 * the road polygon under the wheel (cnt & 0x7FF when cnt & 0x30, so field 0); update_game_data copies those words to the CarData record this reads;
 * respawn and init_road clear them. Over the polygon tables of all 19 road resources (139_road_TRACK1 .. 157_road_OBSTACLE1) the largest field
 * is 25 (tools/native/road_palette_index.py). A field of 26..31 (no road holds one) reads the words the original's address names past the
 * palette (ARRAY_AT_RUN). */
#define PALETTE_WORDS 26
static u32 palette_pick(const u32 *palette, u16 flags)
{
    return ARRAY_AT_RUN(palette, PALETTE_WORDS, (flags & 63488) >> 11);
}

static u32 with_alpha(u32 word, u32 alpha)
{
    return (word & 0xFFFFFF00u) | (alpha & 0xFFu);
}

void pp_car_draw_cb(CarSlot *ent, s16 alive)
{
    CarData *c;
    CarPartSlot *mdl;
    const Car *st;
    const u32 *palette;
    u32 p0, p1, p2, p3;
    u32 col_a;                 /* the body colour (the part colour word) */
    u32 col_b0, col_b1;        /* the two object colours of the model entry */
    u8 mix[4];
    s16 slot, car;
    s32 hidden, m14, m10, v1, id, a3, k;
    u16 tex0, t;
    f32 f0, f2, g;
    s32 sel;

    slot = ent->handle;
    car = ent->index;
    if (alive == 0) {
        if (slot >= 0)
            scene_node_hide((s32)slot, 1, 15);
        ent->cb = 0;
        ent->handle = -1;
        return;
    }
    tex0 = SCENE_NODE(slot).id;
    c = &ARRAY_AT(game_car, car);
    hidden = (c->flags & 16) != 0;
    mdl = &ARRAY_AT(car_part_slots, car);
    m14 = mdl->node;
    m10 = mdl->companion_node_a;
    st = &ARRAY_AT(cars, car);
    if (st->car_type == 2)
        pp_car_exhaust_flames_update(car, hidden);
    palette = (const u32 *)ARRAY_AT(venue_ptr_table, track_index);   /* the 26 colour words of the track's palette (venue_palettes) */
    p0 = palette_pick(palette, (u16)c->sound_flags_0);
    p3 = palette_pick(palette, (u16)c->sound_flags_3);
    p1 = palette_pick(palette, (u16)c->sound_flags_1);
    p2 = palette_pick(palette, (u16)c->sound_flags_2);
    for (k = 0; k < 3; k++)
        mix[k] = (u8)((color_byte(p3, k) + color_byte(p0, k) + color_byte(p1, k) + color_byte(p2, k)) >> 2);
    f0 = st->wheel_gap[2];
    col_a = 0;
    sel = 0;   /* 1: the colour is the palette entry itself */
    if (20.0f <= f0) {
        f2 = (f0 - 20.0f) * wheel_gap_blend_scale;
        if (1.0f < f2) {
            col_a = palette[ARRAY_AT(track_blend_palette_index, track_index)];
            sel = 1;
        } else if (0.0f < f2) {
            u32 other = palette[ARRAY_AT(track_blend_palette_index, track_index)];

            g = 1.0f - f2;
            for (k = 0; k < 3; k++)
                mix[k] = (u8)pp_f2i_u32((f32)mix[k] * g + (f32)color_byte(other, k) * f2);
        }
    }
    if (!sel) {
        mix[3] = 255;
        col_a = ((u32)mix[0] << 24) | ((u32)mix[1] << 16) | ((u32)mix[2] << 8) | mix[3];
    }
    c->texture1 = c->texture0;
    c->texture0 = col_a;
    col_b0 = ARRAY_AT(track_car_body_colors, track_index).first;
    col_b1 = ARRAY_AT(track_car_body_colors, track_index).second;
    if (c->in_tunnel != 0) {
        if (c->color < 32)
            c->color = 0;
        else
            c->color = c->color - 25;
    } else {
        if (c->color < 225)
            c->color = c->color + 25;
        else
            c->color = 255;
    }
    col_b0 = with_alpha(col_b0, c->color);
    col_b1 = with_alpha(col_b1, c->color);
    if (game_mode == 2 && car > 0) {
        col_a = with_alpha(col_a, 128);
    } else if (game_mode == 6 && (c->pl_flags & 1)) {
        col_a = with_alpha(col_a, c->pl_armour_alpha);
        col_b0 = with_alpha(col_b0, c->pl_armour_alpha);
        col_b1 = with_alpha(col_b1, c->pl_armour_alpha);
    } else {
        col_a = with_alpha(col_a, 255);
    }
    car_parts_color_set(car, &col_a);
    id = mdl->node;
    SCENE_NODE((s16)id).v3C = col_b0;
    SCENE_NODE((s16)id).texture1 = col_b1;
    if (hidden) {
        c->hidden = 0;
        if ((u16)car_model_texture_get(car, 13) != tex0) {
            t = (u16)car_model_texture_get(car, 13);
            SCENE_NODE(ent->handle).id = t;
        }
        scene_node_hide(m10, 1, 15);
        scene_node_hide(m14, 1, 15);
        visual_part_show_set(&ent->handle, 1, (s32)c->view_slot);
        return;
    }
    v1 = (s32)(gstate & 256);
    if (v1 != 0 && cheat_mines_abort.car_mines != 0 && c->hidden == 0) {
        u8 mines_name[17];

        mines_texture_name(mines_name);
        texframes[236].res_id = (u16)pp_res_record_find_by_name(mines_name, 0, (s8)(lang.language - 1), 0);
        c->hidden = 1;
        v1 = (s32)(gstate & 256);
    }
    if (v1 != 0 && cheat_mines_abort.car_mines == 0 && c->hidden != 0)
        c->hidden = 0;
    if (c->hidden != 0) {
        if (tex0 != texframes[236].res_id)
            SCENE_NODE(ent->handle).id = texframes[236].res_id;
        scene_node_hide(m10, 1, 15);
        scene_node_hide(m14, 1, 15);
        visual_part_show_set(&ent->handle, c->render_state >= 2, (s32)c->view_slot);
        return;
    }
    if (gstate & 256)
        return;
    visual_part_show_set(&ent->handle, c->render_state >= 2, (s32)c->view_slot);
    if (c->in_tunnel != 0) {
        if (c->color < 17) {
            scene_node_hide(m14, 1, 15);
        } else {
            id = mdl->node;
            col_b0 = with_alpha(col_b0, c->color);
            col_b1 = with_alpha(col_b1, c->color);
            SCENE_NODE((s16)id).v3C = col_b0;
            SCENE_NODE((s16)id).texture1 = col_b1;
        }
    } else if ((game_mode == 6 || game_mode == 4) && nplayers >= 3) {
        scene_node_hide(m14, 1, 15);
    } else if ((gstate & 8126464) && fog_level != 0) {
        scene_node_hide(m14, 1, 15);
    } else {
        a3 = c->view_slot;
        if (a3 < 0 || c->render_state >= 2)
            scene_node_show(m14, 0, 15);
        else
            scene_node_hide(m14, 1, 1 << a3);
    }
    if ((u16)car_model_texture_get(car, st->car_type) != tex0) {
        t = (u16)car_model_texture_get(car, st->car_type);
        SCENE_NODE(ent->handle).id = t;
    }
    if (game_mode == 6 && st->respawn >= 0)
        SCENE_NODE(ent->handle).flags |= 2147483648u;
    else if (cheat_invisible_car != 0 || (c->flags & 8))
        SCENE_NODE(ent->handle).flags ^= 2147483648u;
    else
        SCENE_NODE(ent->handle).flags &= 2147483647u;
    if (c->render_state != 1 || nplayers >= 2) {
        scene_node_hide(m10, 1, 15);
        return;
    }
    t = ARRAY_AT(texframes, (s16)(car * 3 + 1)).res_id;
    a3 = c->view_slot;
    {
        ModelRec *node = &SCENE_NODE((s16)m10);
        u32 v0 = node->flags;

        if (node->id != t) {
            node->id = t;
            a3 = c->view_slot;
        }
        if ((u32)(256u << (a3 & 31)) & v0)
            scene_node_show(m10, 0, 1 << a3);
        if (cheat_invisible_car != 0 || (c->flags & 8))
            node->flags ^= 2147483648u;
        else
            node->flags &= 2147483647u;
    }
}
