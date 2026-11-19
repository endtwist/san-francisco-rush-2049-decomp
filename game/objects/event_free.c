/*
 * event_free — moves a list entry into the active list.
 *
 * Masks the entry's word at +8 with the word at 0x80146104. If the byte at +13
 * is set the entry is first removed from the list at 0x80149860 and the byte
 * cleared. It is then inserted into the list at 0x80149808, before that list's
 * element at +8, and the byte at +12 is set to 1. The entry arrives in the
 * register the caller leaves it in (ipa_s0).
 *
 * ROM: 0x80098874 (100 bytes)
 *
 * Native: the entry is an event node (heap_800992AC_384: handle at +8, busy +12, active +13); the two list operations stay registry
 * calls on the list headers and the node's address, as in event_post. The free list's head word is the model's event_free_list.head.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef event_free   /* rom_calls.h names the registry call; this file defines the function */

void pp_event_free(heap_800992AC_384 *ev);

/* event_free @ 0x80098874 */
void pp_event_free(heap_800992AC_384 *ev)
{
    ev->handle = (u32)((s32)ev->handle & snd_handle.index_mask);
    if (ev->active != 0) {
        list_remove(0x80149860u, nat_map_n64(ev));
        ev->active = 0;
    }
    list_insert_before(0x80149808u, nat_map_n64(ev), event_free_list.head);
    ev->busy = 1;
}

PPRet pp_thunk_event_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_event_free((heap_800992AC_384 *)nat_obj_at(NAT_SID_heap_800992AC_384, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_event_free = { "event_free", 0x80098874u, "i", 'v', 32, pp_thunk_event_free, 'g' };
