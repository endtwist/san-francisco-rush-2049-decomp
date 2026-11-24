/*
 * pak_block_verify — validates the header of a loaded pak save block.
 *
 * `handle` is the slot of a ghost's pak entry; the block is the entry's ghost block. The block's format byte must be 0x11 and the
 * checksum of its header bytes after the format byte (0x40 of them) must equal the header's checksum word; when `both` is set the
 * checksum of the deflated stream must also equal the header's stream checksum. Any failure makes the result 1. With `del` set, a
 * failure instead deletes the entry's note (pak_note_delete, when it has one) and returns 0.
 *
 * ROM: 0x800C7110 (240 bytes)
 */
#include "native/nat_ghost.h"
void pak_note_delete(PakNoteHandle *node);

u32 pp_pak_block_checksum(const u8 *data, u32 size);

s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both);

/* pak_note_delete on the entry's note, when it has one; the verify result of a failure with `del` set */
static s32 fail_delete(const PakEntry *entry)
{
    if (entry->note != NULL) {
        pak_note_delete(entry->note);
    }
    return 0;
}

s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both)
{
    PakEntry *entry = ghost_entry(handle);
    GhostHeader *block = ghost_header(entry);
    u8 raw[GHOST_HEADER_BYTES];
    s32 bad = 0;

    ghost_header_encode(block, raw);

    if (block->format != 0x11) {
        bad = 1;
        if (del != 0) {
            return fail_delete(entry);
        }
    }
    if (pp_pak_block_checksum(raw + 4, 0x40u) != block->checksum) {
        bad = 1;
        if (del != 0) {
            return fail_delete(entry);
        }
    }
    if (both == 0) {
        return bad;
    }
    {
        NatWin window;
        u8 *stream = nat_win_open(&window, nat_map_n64(block) + GHOST_HEADER_BYTES, block->bytes);   /* the stream behind the header: a heap payload */
        u32 sum = pp_pak_block_checksum(stream, block->bytes);

        nat_win_close(&window);
        if (sum == block->stream_sum) {
            return bad;
        }
    }
    if (del != 0) {
        return fail_delete(entry);
    }
    return 1;
}
