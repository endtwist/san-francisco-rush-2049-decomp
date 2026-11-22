/*
 * ghost_entries_drop — drops the ghost entry that belongs to a note id.
 *
 * Looks first in the ghost list at 0x8012E6D8 for the node whose object
 * has primary_id == `identifier`. If found, every player slot whose handle
 * is that node is cleared, the node is passed to the callee at 0x80094A54
 * and removed with list_remove. Otherwise the pending list at 0x80152020 is
 * searched for an object with secondary_id == `identifier`; that node is
 * removed with list_remove and its object pointer cleared.
 *
 * ROM: 0x80094C28 (248 bytes)
 * Native: the nodes are GhostRefA (ghost list) and GhostRefB (pending list) link records (heap_types.spec): `next` of a node is its object, and the object's `next`
 * is the node after it. The two list headers are the generic list records the list routines take by address (their head words are ghost_refs_a and
 * ghost_refs_b). A player's handle word (handle_48) holds the node's N64 address. A node without an object is a fault (the original read low memory).
 * This is the completion callback of a note object (PakNote.func); pak_note_delete and pak_notes_close_all call it through the registry.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_records_remove_owner(s32 handle);

void pp_ghost_entries_drop(u32 identifier);

/* the list header record the list routines take by address: its head word (+8) is the root ghost_refs_a (ghost list) or ghost_refs_b (pending list) */
static u32 list_header(const void *head_word)
{
    return nat_map_n64(head_word) - 8u;
}

/* the object of a node of the first list (it holds the id and the link to the next node) */
static GhostRefA *object_a(GhostRefA *node)
{
    if (node->next == NULL)
        pp_fault("ghost node without an object", 0);
    return node->next;
}

static GhostRefB *object_b(GhostRefB *node)
{
    if (node->next == NULL)
        pp_fault("pending ghost node without an object", 0);
    return node->next;
}

void pp_ghost_entries_drop(u32 identifier)
{
    GhostRefA *node;
    GhostRefB *pending;
    s32 i;

    for (node = ghost_refs_a.first; node != NULL; node = object_a(node)->next) {
        if ((u32)object_a(node)->id == identifier) {
            for (i = 0; i < num_humans; i++) {
                if (nat_map_n64(NAT_AT(players, i).handle_48) == nat_map_n64(node))
                    NAT_AT(players, i).handle_48 = NULL;
            }
            pp_records_remove_owner(nat_map_n64(node));
            list_remove(list_header(&ghost_refs_a), nat_map_n64(node));
            return;
        }
    }
    for (pending = ghost_refs_b.first; pending != NULL; pending = object_b(pending)->next) {
        if ((u32)object_b(pending)->id == identifier) {
            list_remove(list_header(&ghost_refs_b), nat_map_n64(pending));
            pending->next = NULL;
            return;
        }
    }
}

PPRet pp_thunk_ghost_entries_drop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list heads as plain words of the image: make the first node of each list an object, its chain follows */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_a)
        ghost_refs_a.first = (GhostRefA *)nat_obj_at(NAT_SID_GhostRefA, first_a);
    if (first_b)
        ghost_refs_b.first = (GhostRefB *)nat_obj_at(NAT_SID_GhostRefB, first_b);
    pp_ghost_entries_drop(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_entries_drop = { "ghost_entries_drop", 0x80094C28u, "i", 'v', 32, pp_thunk_ghost_entries_drop, 'g' };
