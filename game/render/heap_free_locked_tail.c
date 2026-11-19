/*
 * heap_free_locked_tail — frees a heap block under the heap lock.
 *
 * Takes the heap lock (a blocking receive on its queue), frees the block that
 * holds `address` with tag 0 (heap_free: poisons it and merges it with free
 * neighbours) and gives the lock back. Nothing is rendered. Same work as
 * heap_free_locked at 0x800960D4; this copy sits at the end of the render
 * overlay's code.
 *
 * ROM: 0x8010FCC0 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#undef heap_free     /* rom_calls.h names the registry call; the native heap_free of game/memory/heap_free.c is called directly */

void heap_free(u32 address, s32 tag);
void heap_free_locked_tail(u32 address);

/* Frees the block that holds `address` (tag 0) while holding the heap lock: a blocking receive on the lock queue, the native heap_free (which
 * poisons the block and merges it with free neighbours), a send that gives the lock back. */
void heap_free_locked_tail(u32 address)
{
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free(address, 0);
    rom_osSendMesg(0x80152770u, 0, 0);
}

PPRet pp_thunk_heap_free_locked_tail(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    heap_free_locked_tail(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free_locked_tail = { "heap_free_locked_tail", 0x8010FCC0u, "i", 'v', 32, pp_thunk_heap_free_locked_tail, 'g' };
