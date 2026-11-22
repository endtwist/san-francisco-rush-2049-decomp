/*
 * ui_boxes_release_all — releases the blits of all UI box records (the name does
 * not match).
 *
 * Walks the 16 records of 32 bytes at 0x80116DE4 (the table ends at
 * 0x80116FE4). A record whose flag byte (+0) is set is released when `arg0` is
 * nonzero or its byte +1 is zero: its five blit handles (words at +12 to +28)
 * are removed with RemoveBlit and zeroed, and the flag byte is cleared.
 *
 * ROM: 0x800B45BC (176 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "rom_calls.h"
#undef RemoveBlit
void RemoveBlit(Blit *blit);

void pp_ui_boxes_release_all(s32 arg0);

/* Releases every box that is in use and, unless `all` is set, not owned (byte +1 zero). */
void pp_ui_boxes_release_all(s32 all)
{
    s32 b;
    s32 i;
    for (b = 0; b < MX_COUNT(arr_80116DE4); b++) {
        arr_80116DE4_t *box = &arr_80116DE4[b];
        if (box->active != 0 && (all != 0 || (s8)box->own == 0)) {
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
}

PPRet pp_thunk_ui_boxes_release_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_boxes_release_all((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_boxes_release_all = { "ui_boxes_release_all", 0x800B45BCu, "i", 'v', 32, pp_thunk_ui_boxes_release_all, 'g' };
