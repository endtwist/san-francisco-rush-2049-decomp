/*
 * ui_box_create — creates a UI box group.
 *
 * Takes the first free group of the 16 at 0x80116DE4 (32 bytes each; returns the last group when none is free), orders the corners, and fills in the rectangle, style and
 * the two extra words, plus the ownership argument.
 *
 * ROM: 0x800B3B4C (448 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

arr_80116DE4_t *ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, BlitFn anim, s32 word44, s32 own);
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2);   /* ui_box_move.c */

/* With no free group the result is the position after the last one (the original's group pointer has run off the table: a value, never
 * dereferenced here); the caller passes it back to the box functions, which take a group by address. */
arr_80116DE4_t *ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, BlitFn anim, s32 word44, s32 own)
{
    arr_80116DE4_t *group;
    s32 i;
    Blit *part[5];

    for (i = 0; i < 16; i++) {
        if (!NAT_AT(arr_80116DE4, i).active)
            break;
    }
    group = arr_80116DE4 + i;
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
        part[i] = pp_NewBlit(NULL, x1, y1);
        group->parts[i] = part[i];
        part[i]->alpha = (u8)style;
        part[i]->image = group->text_a;
        part[i]->anim_func = anim;
        part[i]->anim_id = (u32)word44;
        part[i]->unk_30 = 0;
    }
    part[0]->unk_30 = (s32)nat_map_n64(group);     /* the handle of the box the first blit belongs to */
    part[0]->image = group->text_b;
    part[1]->image = group->text_b;
    part[3]->image = group->text_b;
    part[4]->image = group->text_b;
    pp_ui_box_move_record(group, x1, y1, x2, y2);
    return group;
}

/* The entry of the files that create a box without a callback and still declare word40 as an integer (every caller but pause_panel_setup passes 0):
 * a callback goes through ui_box_create. */
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own)
{
    if (word40 != 0)
        pp_fault("pp_ui_box_create: a box callback is passed to ui_box_create", (u32)word40);
    return ui_box_create(x1, y1, x2, y2, style, NULL, word44, own);
}

PPRet pp_thunk_ui_box_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    BlitFn anim = (BlitFn)nat_callback_of(a[5].v.i);
    arr_80116DE4_t *group;

    if (anim == NULL && a[5].v.i != 0)
        pp_fault("ui_box_create: the callback word is no function of nat_callbacks", a[5].v.i);
    group = ui_box_create((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, anim,
                          (s32)a[6].v.i, (s32)a[7].v.i);
    /* the position after the table (no free group) is an address value only the harness compares */
    r.i = group == arr_80116DE4 + 16 ? nat_map_n64(arr_80116DE4) + 16u * 32u : nat_map_n64(group);
    return r;
}
const PPPortInfo pp_info_ui_box_create = { "ui_box_create", 0x800B3B4Cu, "iiiiiiii", 'i', 32, pp_thunk_ui_box_create, 'g' };
