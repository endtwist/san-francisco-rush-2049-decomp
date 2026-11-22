/*
 * ghost_load_inflate — inflates a saved ghost into RAM on first use.
 *
 * `h` is a pointer to an object whose data block (the MenuData reached
 * through its +40 field) describes the ghost. If the data block has no
 * buffer yet, one is allocated with heap_handle_alloc using the block's tag
 * and stored in the object (+36) and the block (+76). The compressed data
 * at block +88, with its size from +60, is inflated into it through
 * inflate_ram; the entry count (+84) is set to the inflated byte count
 * divided by 3, the pak block checksum routine (0x800B466C) is run on the
 * buffer and the block is marked loaded (+5). Does nothing when a buffer
 * already exists.
 *
 * ROM: 0x800CBE08 (132 bytes)
 *
 * Native: `h` is the PakEntrySlot of the ghost's entry; the entry's `image` is the GhostHandle of the ghost block (GhostHeader: the deflated stream at
 * +88, its length `bytes`, the inflated length `samples_bytes`, the sample buffer `offset`, the entry count `tail`, the `loaded` flag) and its
 * `samples` the GhostDataHandle that heap_handle_alloc makes for the buffer. The handle slot heap_handle_alloc answers is made an object where the
 * entry takes it (as ghost_record_insert does with a record's handle); inflate_ram and pak_block_checksum stay registry calls on the N64 addresses of
 * the block's stream and of the buffer (the sample bytes are no state members). An entry without a ghost block (the original read through
 * address 0) is a fault.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
u32 pp_heap_handle_alloc(Heap *heap, u32 size);

void pp_ghost_load_inflate(PakEntrySlot *h);

void pp_ghost_load_inflate(PakEntrySlot *h)
{
    PakEntry *entry = ghost_entry(h);
    GhostHeader *block = ghost_header(entry);

    if (block->offset == NULL) {
        s32 inflated;

        entry->samples = (GhostDataHandle *)nat_obj_at(NAT_SID_GhostDataHandle, (u32)pp_heap_handle_alloc(NULL, block->samples_bytes));
        block->offset = entry->samples->samples;
        inflated = inflate_ram(nat_map_n64(block) + 88u, (s32)block->bytes, nat_map_n64(block->offset));
        block->tail = (u32)(inflated / 3);
        pak_block_checksum(nat_map_n64(block->offset), inflated);
        block->loaded = 1;
    }
}

PPRet pp_thunk_ghost_load_inflate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_ghost_load_inflate(ghost_slot_arg(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_ghost_load_inflate = { "ghost_load_inflate", 0x800CBE08u, "i", 'v', 32, pp_thunk_ghost_load_inflate, 'g' };
