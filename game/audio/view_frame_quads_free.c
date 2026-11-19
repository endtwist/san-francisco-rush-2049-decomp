/*
 * view_frame_quads_free — releases one blit handle and four polygon records.
 *
 * If the s32 at 0x80114624 is non-zero it is passed to RemoveBlit and cleared.
 * Then each non-zero s32 in the four slots at 0x80114628..0x80114637 is freed
 * with poly_record_free and set to 0. Despite the name nothing here touches
 * sound.
 *
 * ROM: 0x800B557C (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "rom_calls.h"

void pp_view_frame_quads_free(void);

/* Releases the frame blit (arr_801145D4[5]) and the four polygon records of the view frame. */
void pp_view_frame_quads_free(void)
{
    s32 i;
    if (arr_801145D4[5].unk_0 != 0) {
        RemoveBlit(arr_801145D4[5].unk_0);
        arr_801145D4[5].unk_0 = 0;
    }
    for (i = 0; i < MX_COUNT(arr_80114628); i++) {
        if ((s32)NAT_AT(arr_80114628, i) != 0) {
            poly_record_free(arr_80114628[i]);
            arr_80114628[i] = 0;
        }
    }
}

PPRet pp_thunk_view_frame_quads_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_frame_quads_free();
    return r;
}
const PPPortInfo pp_info_view_frame_quads_free = { "view_frame_quads_free", 0x800B557Cu, "", 'v', 32, pp_thunk_view_frame_quads_free, 'g' };
