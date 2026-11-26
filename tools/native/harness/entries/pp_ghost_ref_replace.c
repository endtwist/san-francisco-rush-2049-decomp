/*
 * pp_ghost_ref_replace -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The case keeps the list heads as plain words of the image: the first entry of each list is made an object so the head points at it.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "native/nat_thunk.h"
#include "native/nat_buf.h"

void pp_ghost_ref_replace(s32 arg0, s32 arg1);

static PPRet dc_thunk_pp_ghost_ref_replace(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list heads as plain words of the image: make the first entry of each list an object so the head points at it */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_a) {
        ghost_refs_a.first = (GhostRefA *)nat_obj_at(NAT_SID_GhostRefA, first_a);
    }
    if (first_b) {
        ghost_refs_b.first = (GhostRefB *)nat_obj_at(NAT_SID_GhostRefB, first_b);
    }
    pp_ghost_ref_replace((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pp_ghost_ref_replace = { "ghost_ref_replace", 0x800949D4u, "ii", 'v', 32, dc_thunk_pp_ghost_ref_replace, 'g' };
