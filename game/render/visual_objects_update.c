/*
 * visual_objects_update — calls a handler on every enabled visual node.
 *
 * Walks the four lists of visual nodes at 0x80144D60 (16 bytes apiece, head
 * at +8) and, for every node whose body has a non-zero word at +72, calls
 * 0x800A2378 with the node and `action`. The body's word +0 links to the next
 * node.
 *
 * Native: the four lists are pak_note_lists[4]; a node is a PakNoteHandle and its body the PakNote it points at (next, enabled). The handler is
 * pak_note_flush_locked, which makes registry calls of its own: under the harness the call is replayed through the registry with the node's
 * N64 address (a direct call would put those calls into this function's log), in the end state it is the direct call.
 *
 * ROM: 0x800B55FC (140 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef pak_note_flush_locked     /* rom_calls.h: the registry call macro of the callee */

void pp_visual_objects_update(s32 action);
s32 (pak_note_flush_locked)(PakNoteHandle *h, s32 mode);

void pp_visual_objects_update(s32 action)
{
    s32 i;
    PakNoteHandle *node;

    for (i = 0; i < 4; i++) {
        for (node = NAT_AT(pak_note_lists, i).head; node != NULL; node = node->note->next) {
            if (node->note->enabled != 0) {
                NAT_CALL(pp_call_i(0x800A2378u, "ii", "pak_note_flush_locked", 2, pp_ai(nat_map_n64(node)), pp_ai(action)),
                         (pak_note_flush_locked)(node, action));
            }
        }
    }
}

PPRet pp_thunk_visual_objects_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_visual_objects_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_visual_objects_update = { "visual_objects_update", 0x800B55FCu, "i", 'v', 32, pp_thunk_visual_objects_update, 'g' };
