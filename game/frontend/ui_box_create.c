/*
 * ui_box_create — creates a UI box group.
 *
 * Takes the first free group of the 16 in ui_boxes (when none is free the position after the last group is returned), orders the corners and fills in
 * the group: the colour words made from the style, the ownership argument and the active flag. Its five blits (the four edges and the fill) are
 * created with the animation callback and the selector word given, and placed with ui_box_move_record.
 *
 * ROM: 0x800B3B4C (448 bytes)
 */
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "hud/blit_native.h"
#include "frontend/text_native.h"

/* With no free group the result is the position after the last one (the original's group pointer has run off the table: a value, never
 * dereferenced here); the caller passes it back to the box functions, which take a group by address. */
UiBox *ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, BlitFn anim, s32 anim_id, s32 own)
{
    UiBox *group;
    s32 i;
    Blit *part[5];

    for (i = 0; i < 16; i++) {
        if (!ARRAY_AT(ui_boxes, i).active)
            break;
    }
    group = ui_boxes + i;
    if (i >= 16)
        return group;
    if (x2 < x1) {
        s32 t = x1;
        x1 = x2;
        x2 = t;
    }
    if (y2 < y1) {
        s32 t = y1;
        y1 = y2;
        y2 = t;
    }
    group->text_a[0] = 0;
    group->text_a[1] = 0;
    group->text_a[2] = 16;
    group->text_a[3] = (u8)style;
    group->text_b[0] = 0;
    group->text_b[1] = 0;
    group->text_b[2] = 192;
    group->text_b[3] = (u8)style;
    group->own = (u8)own;
    group->active = 1;
    for (i = 0; i < 5; i++) {
        ARRAY_AT(part, i) = pp_NewBlit(NULL, x1, y1);
        group->parts[i] = ARRAY_AT(part, i);
        ARRAY_AT(part, i)->alpha = (u8)style;
        ARRAY_AT(part, i)->image = group->text_a;
        ARRAY_AT(part, i)->anim_func = anim;
        ARRAY_AT(part, i)->anim_id = (u32)anim_id;
        ARRAY_AT(part, i)->user_word = 0;
    }
    part[0]->box = group;     /* the box the first blit belongs to */
    part[0]->image = group->text_b;
    part[1]->image = group->text_b;
    part[3]->image = group->text_b;
    part[4]->image = group->text_b;
    pp_ui_box_move_record(group, x1, y1, x2, y2);
    return group;
}

/* Creates a box without an animation callback: anim is 0 for every caller but pause_panel_setup, which calls ui_box_create with its callback. */
UiBox *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 anim, s32 anim_id, s32 own)
{
    if (anim != 0)
        pp_fault("pp_ui_box_create: a box callback is passed to ui_box_create", (u32)anim);
    return ui_box_create(x1, y1, x2, y2, style, NULL, anim_id, own);
}
