/*
 * pak_notes_close_all — closes every open note of a port.
 *
 * For each handle on the port's list (0x80144D60 + index * 16, head at
 * +8): calls the object's callback (+8) with the handle if set, frees the
 * image (+72) under the 0x80152770 lock, removes the handle from the
 * list and puts it on the free list at 0x801460E0.
 *
 * ROM: 0x800A3640 (204 bytes)
 * Native: the port lists are pak_note_lists[] and the free list pak_801460E0, a handle is a PakNoteHandle and its object a PakNote (the callback is its code
 * address `func`, called through the registry: ghost_entries_drop; the image is the member `enabled`, the N64 address of a heap payload). The callees take
 * N64 addresses (nat_map_n64). A port outside the four lists is a fault (NAT_AT); the next handle is read before the callback runs, as the original did.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_list.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
void heap_free(void *payload, s32 tag);

extern void pp_ghost_entries_drop(u32 identifier);   /* save/ghost_entries_drop.c: the only target of PakNote.func (nat_dispatch.h NAT_PAK_NOTE_TARGETS) */

void pp_pak_notes_close_all(s32 index);

NAT_LIST_CHECK(pak_note_lists_t, head, tail);
NAT_LIST_CHECK(pak_801460E0_t, head, tail);

void pp_pak_notes_close_all(s32 index)
{
    PakNoteHandle *handle = NAT_AT(pak_note_lists, index).head;

    while (handle != NULL) {
        PakNote *object = handle->note;
        PakNoteHandle *next = object->next;

        if (object->func != 0) {
            pp_ghost_entries_drop(nat_map_n64(handle));
        }
        if (object->enabled != 0) {
            nat_heap_lock_take();
            heap_free(nat_map_host((u32)object->enabled), 0);
            nat_heap_lock_give();
            object->enabled = 0;
        }
        pp_list_remove((NatList *)&NAT_AT(pak_note_lists, handle->note->port), handle);
        pp_list_insert_before((NatList *)&pak_801460E0, handle, pak_801460E0.head);
        handle = next;
    }
}

PPRet pp_thunk_pak_notes_close_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_notes_close_all((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_notes_close_all = { "pak_notes_close_all", 0x800A3640u, "i", 'v', 32, pp_thunk_pak_notes_close_all, 'g' };
