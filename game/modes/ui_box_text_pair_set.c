/*
 * ui_box_text_pair_set — sets the text of five blit rows from two 4-byte strings.
 *
 * Copies the 4 bytes at arg1 to arg0+2..5 and the 4 bytes at arg2 to arg0+6..9, then for
 * each of the five blit objects held at arg0+12, +16, ... points its text at the first
 * copy for the object at index 8 (the third) and at the second copy for the others, sets
 * its byte +24 from the fourth byte of the matching source, and calls UpdateBlit.
 * Despite its name it checks no unlock.
 *
 * ROM: 0x800DC794 (248 bytes)
 * dc-direct: 0x80094EC8=hud/UpdateBlit.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

void pp_ui_box_text_pair_set(arr_80116DE4_t *box, const u8 *first, const u8 *second);

/* ui_box_text_pair_set @ 0x800DC794 */
void pp_ui_box_text_pair_set(arr_80116DE4_t *box, const u8 *first, const u8 *second)
{
    s32 i;

    memcpy(box->text_a, first, 4);
    memcpy(box->text_b, second, 4);
    for (i = 0; i < 5; i++) {
        Blit *part = box->parts[i];

        if (i == 2) {
            part->image = nat_map_n64(box->text_a);
            part->alpha = first[3];
        } else {
            part->image = nat_map_n64(box->text_b);
            part->alpha = second[3];
        }
        pp_UpdateBlit(part);
    }
}

PPRet pp_thunk_ui_box_text_pair_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u8 first[4], second[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        first[i] = nt_rd8(a[1].v.i + i);
        second[i] = nt_rd8(a[2].v.i + i);
    }
    pp_ui_box_text_pair_set((arr_80116DE4_t *)nat_ptr(a[0].v.i), first, second);
    return r;
}
const PPPortInfo pp_info_ui_box_text_pair_set = { "ui_box_text_pair_set", 0x800DC794u, "iii", 'v', 32, pp_thunk_ui_box_text_pair_set, 'g' };
