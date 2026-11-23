/*
 * view_frame_quads_free — releases one blit handle and four polygon records.
 *
 * If the view frame's blit word is non-zero its blit chain is passed to RemoveBlit
 * and the word is cleared. Then each of the four point list slots that holds a
 * list has its polygon record freed with poly_record_free and is cleared.
 * Despite the name nothing here touches sound.
 *
 * ROM: 0x800B557C (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "hud/blit_native.h"
#include "render/poly_native.h"
void poly_record_free(s32 record);   /* render/poly_record_free.c */

void pp_view_frame_quads_free(void);

/* Releases the frame blit (unk_80114624) and the four polygon records of the view frame. */
void pp_view_frame_quads_free(void)
{
    s32 i;
    if (unk_80114624 != 0) {
        RemoveBlit((Blit *)nat_map_host((u32)unk_80114624));
        unk_80114624 = 0;
    }
    for (i = 0; i < MX_COUNT(point_lists); i++) {
        PointListSlot *slot = &NAT_AT(point_lists, i);

        if (slot->list != NULL) {
            poly_record_free(poly_record_of(nat_map_n64(slot->list)));
            slot->list = NULL;
        }
    }
}
