/*
 * stat_race_end — end-of-race release of a car's model buffer.
 *
 * Frees the heap block that the car model slot `index` points at (the slot's data
 * buffer, car_model_slots[index], the table starting at index -3), with the ROM's
 * poison fill and its merge with the neighbouring free blocks, under the lock at
 * 0x80152770. The find and free steps are the ROM's heap routines (the same body
 * as heap_free.c, which the native code calls directly), on the native Heap and Block records.
 *
 * Native: the buffer address is the slot's typed data pointer. The slot's pointer is
 * not cleared (the ROM did not clear it either: it only passes the address on).
 *
 * ROM: 0x800FE4AC (116 bytes)
 *
 * dc-direct: 0x80095FD8=game/memory/heap_free.c, 0x80095EC0=game/memory/heap_poison.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void stat_race_end(s32 index);
void heap_free(void *payload, s32 tag);   /* memory/heap_free.c */

void stat_race_end(s32 index)
{
    nat_heap_lock_take();
    heap_free(car_model_slots[nat_idx(index + 3, 32)].data, 0);
    nat_heap_lock_give();
}

PPRet pp_thunk_stat_race_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    stat_race_end((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stat_race_end = { "stat_race_end", 0x800FE4ACu, "i", 'v', 32, pp_thunk_stat_race_end, 'g' };
