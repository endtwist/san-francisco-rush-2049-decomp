/*
 * res_slot_release — frees the data of one resource slot.
 *
 * Called for every loaded slot by race_load_slots_reset and by the state change's pre-process (wheel_setup_initial path) on
 * the way into the race. Slot i of the 64 resource slots: with no data word nothing happens. Otherwise it waits for the gfx
 * task count to reach 0 (on the host the wait hands time on through race_load_spin_hook, which the threaded boot sets),
 * takes the heap lock (osRecvMesg on the queue 0x80152770, blocking), frees the data block (heap_free, tag 0), gives the lock
 * back (osSendMesg, not blocking), clears the data word and zeroes the slot's three directory entries (a pointer and a count each) (objects,
 * textures, palettes).
 *
 * ROM: 0x80096130 (264 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
void heap_free(void *payload, s32 tag);

extern void (*race_load_spin_hook)(void);
void res_slot_release(s32 i);

void res_slot_release(s32 i)
{
    ResSlot *slot;

    NAT_IDX(i, 64);
    slot = &arr_80156D38[i];
    if (slot->p0C == 0)
        return;
    while (taskcount != 0) {
        if (!race_load_spin_hook)
            pp_fault("race_load: gfx task count != 0 and no host spin hook (only the threaded boot can wait here)", 0x80096130u);
        race_load_spin_hook();
    }
    nat_heap_lock_take();
    heap_free(nat_map_host(slot->p0C), 0);
    nat_heap_lock_give();
    slot->p0C = 0;
    model_tabs[i].ptr = NULL;
    model_tabs[i].count = 0;
    arr_80151AE8[i].first = NULL;
    arr_80151AE8[i].count = 0;
    arr_80138670[i].pal = NULL;
    arr_80138670[i].count = 0;
}

PPRet pp_thunk_res_slot_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    res_slot_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_release = { "res_slot_release", 0x80096130u, "i", 'v', 32, pp_thunk_res_slot_release, 'h' };
