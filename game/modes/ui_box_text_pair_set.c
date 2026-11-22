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

void pp_UpdateBlit(Blit *spr);

/* The text box record: two 4-byte strings it keeps for its blits (N64 +2 and +6) and the five blits that draw it (+12 .. +28). The first
 * two bytes are not read here. */
typedef struct UiTextPair {
    u8 text_a[4];
    u8 text_b[4];
    Blit *part[5];
} UiTextPair;

void pp_ui_box_text_pair_set(UiTextPair *box, const u8 *first, const u8 *second);

/* ui_box_text_pair_set @ 0x800DC794 */
void pp_ui_box_text_pair_set(UiTextPair *box, const u8 *first, const u8 *second)
{
    s32 i;

    memcpy(box->text_a, first, 4);
    memcpy(box->text_b, second, 4);
    for (i = 0; i < 5; i++) {
        Blit *part = box->part[i];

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
    UiTextPair box;
    u8 first[4], second[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        first[i] = nt_rd8(a[1].v.i + i);
        second[i] = nt_rd8(a[2].v.i + i);
    }
    for (i = 0; i < 4; i++) {
        box.text_a[i] = nt_rd8(a[0].v.i + 2 + i);
        box.text_b[i] = nt_rd8(a[0].v.i + 6 + i);
    }
    for (i = 0; i < 5; i++)
        box.part[i] = (Blit *)nat_ptr(nt_rd32(a[0].v.i + 12 + 4 * i));
    nat_foreign_add(a[0].v.i + 2, 8, box.text_a, 8, 0, 0, "ui text box strings");     /* so nat_map_n64(box.text_*) gives the record's address back */
    pp_ui_box_text_pair_set(&box, first, second);
    nat_foreign_remove(box.text_a);                      /* the bytes go back to the global blocks, then get their new values */
    for (i = 0; i < 4; i++) {
        nt_wr8(a[0].v.i + 2 + i, box.text_a[i]);
        nt_wr8(a[0].v.i + 6 + i, box.text_b[i]);
    }
    return r;
}
const PPPortInfo pp_info_ui_box_text_pair_set = { "ui_box_text_pair_set", 0x800DC794u, "iii", 'v', 32, pp_thunk_ui_box_text_pair_set, 'g' };
