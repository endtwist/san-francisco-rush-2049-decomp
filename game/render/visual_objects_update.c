/*
 * visual_objects_update — calls a handler on every enabled visual node.
 *
 * Walks the four lists of visual nodes at 0x80144D60 (16 bytes apiece, head
 * at +8) and, for every node whose body has a non-zero word at +72, calls
 * 0x800A2378 with the node and `action`. The body's word +0 links to the next
 * node.
 *
 * Native: the four lists are pak_note_lists[4]; a node is a PakNoteHandle and its body the PakNote it points at (next, enabled). The handler is
 * pak_note_flush_locked, called directly.
 *
 * ROM: 0x800B55FC (140 bytes)
 
 *
 * dc-direct: 0x800A2378=save/pak_note_flush_locked.c
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_visual_objects_update(s32 action);
s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode);

void pp_visual_objects_update(s32 action)
{
    s32 i;
    PakNoteHandle *node;

    for (i = 0; i < 4; i++) {
        for (node = NAT_AT(pak_note_lists, i).head; node != NULL; node = node->note->next) {
            if (node->note->enabled != 0) {
                pak_note_flush_locked(node, action);
            }
        }
    }
}
