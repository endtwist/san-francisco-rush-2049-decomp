/*
 * ui_box_release — releases the blits of one UI box record (the name
 * does not match).
 *
 * Does nothing for a null pointer or when the record's flag byte (+0) is zero.
 * Otherwise removes the five blits whose handles are the words at +12, +16, +20,
 * +24 and +28 (RemoveBlit; handles that are 0 are skipped, the others are
 * zeroed) and clears the flag byte. The record has the layout of the 32-byte
 * entries of the table at 0x80116DE4.
 *
 * ROM: 0x800DC720 (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef RemoveBlit

void pp_ui_box_release(arr_80116DE4_t *box);
void RemoveBlit(Blit *blit);

void pp_ui_box_release(arr_80116DE4_t *box)
{
    s32 i;
    if (box != NULL && box->active != 0) {
        for (i = 0; i < 5; i++) {
            Blit **slot = &box->parts[i];
            if (*slot != NULL) {
                RemoveBlit(*slot);
                *slot = NULL;
            }
        }
        box->active = 0;
    }
}

PPRet pp_thunk_ui_box_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_box_release(a[0].v.i ? (arr_80116DE4_t *)nat_ptr(a[0].v.i) : NULL);
    return r;
}
const PPPortInfo pp_info_ui_box_release = { "ui_box_release", 0x800DC720u, "i", 'v', 32, pp_thunk_ui_box_release, 'g' };
