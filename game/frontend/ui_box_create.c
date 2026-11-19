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

arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);

/* The five blit handles of a box record (words at +12 to +28; the model holds the first as part_vj_part and the rest as raw_10). */
static u32 *ui_box_handle(arr_80116DE4_t *box, s32 i)
{
    return i == 0 ? &box->part_vj_part : &NAT_AT(box->raw_10, i - 1);
}

/* With no free group the result is the position after the last one (the original's group pointer has run off the table: a value, never
 * dereferenced here); the caller passes it back to the box functions, which take a group by address. */
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own)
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
    group->unk_2 = 0;
    group->unk_3 = 0;
    group->unk_4 = 16;
    group->unk_5 = (u8)style;
    group->unk_6 = 0;
    group->unk_7 = 0;
    group->g = 192;
    group->h = (u8)style;
    group->own = (u8)own;
    group->active = 1;
    for (i = 0; i < 5; i++) {
        u32 *handle = ui_box_handle(group, i);
        *handle = pp_call_i(0x800B3704u, "iiii", "NewBlit", 4, pp_ai(0), pp_ai((u32)x1), pp_ai((u32)y1), pp_ai(0));
        part[i] = (Blit *)nat_ptr(*handle);
        part[i]->alpha = (u8)style;
        part[i]->image = nat_map_n64(&group->unk_2);
        part[i]->anim_func = (u32)word40;
        part[i]->anim_id = (u32)word44;
        part[i]->unk_30 = 0;
    }
    part[0]->unk_30 = (s32)nat_map_n64(group);     /* the handle of the box the first blit belongs to */
    part[0]->image = nat_map_n64(&group->unk_6);
    part[1]->image = nat_map_n64(&group->unk_6);
    part[3]->image = nat_map_n64(&group->unk_6);
    part[4]->image = nat_map_n64(&group->unk_6);
    ui_box_move(nat_map_n64(group), (u32)x1, (u32)y1, (u32)x2, (u32)y2);
    return group;
}

PPRet pp_thunk_ui_box_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    arr_80116DE4_t *group = pp_ui_box_create((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i,
                                             (s32)a[6].v.i, (s32)a[7].v.i);
    /* the position after the table (no free group) is an address value only the harness compares */
    r.i = group == arr_80116DE4 + 16 ? nat_map_n64(arr_80116DE4) + 16u * 32u : nat_map_n64(group);
    return r;
}
const PPPortInfo pp_info_ui_box_create = { "ui_box_create", 0x800B3B4Cu, "iiiiiiii", 'i', 32, pp_thunk_ui_box_create, 'g' };
