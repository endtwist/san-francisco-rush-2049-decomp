/*
 * heap_system_init — initialises the default heap and the heap lock.
 *
 * On its first call (guarded by heap_lock_created) it creates the heap lock, a one-slot message
 * queue, and posts one message so the lock starts free. It then sets up the default heap: the
 * header sits at the first 32-byte boundary at or after the heap region start and its end is the
 * RAM size (with the top bit set); when that end is at or above (more than 4 MB of RAM)
 * it also sets expansion_pak. Finally heap_init(heap, count, a) builds the heap. The file includes
 * a private copy of heap_region_init.
 *
 * ROM: 0x800E7D0C (196 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat.h"

void heap_init(Heap *heap, u16 count, u16 a);
void pp_heap_system_init(u16 count, u16 a);

/* the default heap header sits at the first 32-byte boundary at or after the heap region start and ends at the
 * RAM size; more than 4 MB of RAM sets expansion_pak. */
static Heap *heap_region_init(void)
{
    u32 header = (0x8017A640u + 31) & ~31u;
    Heap *h;

    heap.default_heap = header;
    h = (Heap *)nat_obj_new(NAT_SID_Heap, header);       /* heap_init writes every other member */
    h->end = osMemSize | 0x80000000u;
    if ((h->end & 0x7FFFFFFFu) > 0x400000u)               /* more than 4 MB of RAM */
        expansion_pak = 1;
    return h;
}

void pp_heap_system_init(u16 count, u16 a)
{
    if (heap_lock_created == 0) {
        heap_lock_created = 1;
        nat_heap_lock_create();
    }
    heap_init(heap_region_init(), count, a);
}
