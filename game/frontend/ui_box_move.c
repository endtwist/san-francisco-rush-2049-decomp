/*
 * ui_box_move — moves a group of UI boxes to a new rectangle.
 *
 * Orders the corners (x1 <= x2, y1 <= y2) and applies the new rectangle to every box of the group.
 *
 * ROM: 0x800B39BC (400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

/* A group of five blits that draws a box: the four edges and the fill (the pointers are at N64 +12 .. +28 of the group record; the
 * rest of the record is not read here). */
typedef struct UiBoxGroup {
    Blit *part[5];
} UiBoxGroup;

void pp_ui_box_move(const UiBoxGroup *group, s32 x1, s32 y1, s32 x2, s32 y2);

void pp_ui_box_move(const UiBoxGroup *group, s32 x1, s32 y1, s32 x2, s32 y2)
{
    s32 i;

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
    for (i = 0; i < 5; i++) {
        group->part[i]->x = (s16)x1;
        group->part[i]->y = (s16)y1;
        group->part[i]->width = (s16)(x2 - x1);
        group->part[i]->height = (s16)(y2 - y1);
    }
    group->part[0]->height = 1;
    group->part[1]->width = 1;
    group->part[1]->y++;
    group->part[1]->height = (s16)(group->part[1]->height - 2);
    group->part[2]->x++;
    group->part[2]->y++;
    group->part[2]->width = (s16)(group->part[2]->width - 2);
    group->part[2]->height = (s16)(group->part[2]->height - 2);
    group->part[3]->x = (s16)(group->part[3]->x + (group->part[3]->width - 1));
    group->part[3]->width = 1;
    group->part[3]->y++;
    group->part[3]->height = (s16)(group->part[3]->height - 2);
    group->part[4]->y = (s16)(group->part[4]->y + (group->part[4]->height - 1));
    group->part[4]->height = 1;
    for (i = 0; i < 5; i++)
        UpdateBlit(nat_map_n64(group->part[i]));
}

/* The same move for a box record as ui_box_create makes it (arr_80116DE4_t): the five blits are the handle words at N64 +12 .. +28 of the record. */
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2);
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2)
{
    UiBoxGroup group;
    s32 i;

    group.part[0] = (Blit *)nat_ptr(box->part_vj_part);
    for (i = 1; i < 5; i++)
        group.part[i] = (Blit *)nat_ptr(box->raw_10[i - 1]);
    pp_ui_box_move(&group, x1, y1, x2, y2);
}

PPRet pp_thunk_ui_box_move(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    UiBoxGroup group;
    s32 i;

    for (i = 0; i < 5; i++)
        group.part[i] = (Blit *)nat_ptr(nt_rd32(a[0].v.i + 12 + 4 * i));
    pp_ui_box_move(&group, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_ui_box_move = { "ui_box_move", 0x800B39BCu, "iiiii", 'v', 32, pp_thunk_ui_box_move, 'g' };
