/*
 * heap_system_init — initialises the default heap and the heap lock.
 *
 * On its first call (guard byte at 0x80116488) it creates the heap lock, a
 * one-slot message queue at 0x80152770 (buffer 0x801527A0), and posts one
 * message so the lock starts free. It then sets up the default heap pointer
 * 0x801527C8: the heap header sits at the first 32-byte boundary at or after
 * 0x8017A640 and its end is the RAM size from 0x80000318 (with the top bit
 * set); when that end is at or above 0x80400001 (more than 4 MB of RAM) it also
 * sets the byte at 0x80156994. Finally heap_init(heap, count, a) builds the
 * heap. The file includes private copies of heap_block_alloc, heap_init and
 * heap_region_init (0x800E7D04).
 *
 * ROM: 0x800E7D0C (196 bytes)
 * ROM: none (C helper)  heap_region_init
 *
 * Native: the heap header is the Heap object at the default heap address; heap_init (heap_init.c) is called directly and builds the
 * block chain and the handle table (the slot array clear stays a registry call). The lock queue is created by the platform call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#undef heap_free     /* rom_calls.h names the registry calls; these files define the functions */
#undef heap_block_find
#undef heap_block_alloc
#undef heap_alloc_at
#undef heap_init

void heap_init(Heap *heap, u16 count, u16 a);
void pp_heap_system_init(u16 count, u16 a);

/* NOTE: the init-once flag is the byte unk_80116488 */

/* heap_region_init @ 0x800E7D04: the default heap header sits at the first 32-byte boundary at or after 0x8017A640 and ends at the
 * RAM size; more than 4 MB of RAM sets the Expansion Pak byte. */
static Heap *heap_region_init(void)
{
    u32 header = (0x8017A640u + 31) & ~31u;
    Heap *h;

    heap.default_heap = header;
    h = (Heap *)nat_obj_at(NAT_SID_Heap, header);
    h->end = osMemSize | 0x80000000u;
    if (h->end >= 0x80400001u)
        unk_80156994 = 1;
    return h;
}

/* heap_system_init @ 0x800E7D0C: creates the heap lock on the first call, then (re)builds the default heap. */
void pp_heap_system_init(u16 count, u16 a)
{
    if (unk_80116488 == 0) {
        unk_80116488 = 1;
        rom_osCreateMesgQueue(0x80152770u, 0x801527A0u, 1);
        rom_osSendMesg(0x80152770u, 0, 0);
    }
    heap_init(heap_region_init(), count, a);
}

PPRet pp_thunk_heap_system_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_system_init((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_system_init = { "heap_system_init", 0x800E7D0Cu, "ii", 'v', 32, pp_thunk_heap_system_init, 'g' };
