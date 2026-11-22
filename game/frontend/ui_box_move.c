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
#include "hud/blit_native.h"

/* Moves a UI box record (as ui_box_create makes it): the five blits that draw it are the four edges and the fill, parts[0] .. parts[4]. */
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2);

void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2)
{
    Blit *const *part = box->parts;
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
        part[i]->x = (s16)x1;
        part[i]->y = (s16)y1;
        part[i]->width = (s16)(x2 - x1);
        part[i]->height = (s16)(y2 - y1);
    }
    part[0]->height = 1;
    part[1]->width = 1;
    part[1]->y++;
    part[1]->height = (s16)(part[1]->height - 2);
    part[2]->x++;
    part[2]->y++;
    part[2]->width = (s16)(part[2]->width - 2);
    part[2]->height = (s16)(part[2]->height - 2);
    part[3]->x = (s16)(part[3]->x + (part[3]->width - 1));
    part[3]->width = 1;
    part[3]->y++;
    part[3]->height = (s16)(part[3]->height - 2);
    part[4]->y = (s16)(part[4]->y + (part[4]->height - 1));
    part[4]->height = 1;
    for (i = 0; i < 5; i++)
        UpdateBlit(nat_map_n64(part[i]));
}

PPRet pp_thunk_ui_box_move(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_box_move_record((const arr_80116DE4_t *)nat_ptr(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_ui_box_move = { "ui_box_move", 0x800B39BCu, "iiiii", 'v', 32, pp_thunk_ui_box_move, 'g' };
