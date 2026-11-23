/*
 * ghost_load_inflate — inflates a saved ghost into RAM on first use.
 *
 * `h` is the slot of the ghost's pak entry. If the ghost block has no sample buffer yet, one is allocated with heap_handle_alloc
 * (sized by the block's inflated length) and stored in the entry and the block. The deflated stream that follows the block header is
 * inflated into it, the entry count is set to the inflated byte count divided by 3 and the block is marked loaded. Does nothing when
 * a buffer already exists. An entry without a ghost block is a fault.
 *
 * ROM: 0x800CBE08 (132 bytes)
 */
#include "native/nat_ghost.h"
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
int32_t nat_inflate_ram(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);   /* boot/boot_inflate.c */

void pp_ghost_load_inflate(PakEntrySlot *h);

void pp_ghost_load_inflate(PakEntrySlot *h)
{
    PakEntry *entry = ghost_entry(h);
    GhostHeader *block = ghost_header(entry);

    if (block->offset == NULL) {
        s32 inflated;

        entry->samples = (GhostDataHandle *)nat_obj_at(NAT_SID_GhostDataHandle, (u32)pp_heap_handle_alloc(NULL, block->samples_bytes));
        block->offset = entry->samples->samples;
        NatWin window;
        u8 *stream = nat_win_open(&window, nat_map_n64(block) + GHOST_HEADER_BYTES, block->bytes);   /* the deflated stream behind the header: a heap payload */

        inflated = nat_inflate_ram(stream, block->bytes, (u8 *)block->offset, (size_t)block->samples_bytes);
        nat_win_close(&window);
        block->tail = (u32)(inflated / 3);
        /* the original also folded the inflated bytes with pak_block_checksum and dropped the value */
        block->loaded = 1;
    }
}
