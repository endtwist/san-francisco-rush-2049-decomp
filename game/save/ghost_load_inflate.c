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
#include "save/pak_note_image.h"
HandleSlot *heap_handle_alloc(Heap *heap, u32 size);
u32 boot_inflate_ram(const u8 *src, u32 len, u8 *dst, u32 dst_cap);   /* boot/boot_inflate.c: the port of inflate_ram 0x8000697C */

void pp_ghost_load_inflate(PakEntrySlot *h)
{
    PakEntry *entry = ghost_entry(h);
    GhostHeader *block = ghost_header(entry);

    if (block->offset == NULL) {
        s32 inflated;

        entry->samples = (GhostDataHandle *)heap_handle_alloc(NULL, (u32)block->samples_bytes);
        block->offset = entry->samples->samples;
        const u8 *stream = ghost_stream(block);   /* the deflated stream behind the header */

        inflated = (s32)boot_inflate_ram(stream, (u32)block->bytes, (u8 *)block->offset, (u32)block->samples_bytes);
        block->tail = (u32)(inflated / 3);
        /* the original also folded the inflated bytes with pak_block_checksum and dropped the value */
        block->loaded = 1;
    }
}
