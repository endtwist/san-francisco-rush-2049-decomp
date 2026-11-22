/*
 * pak_block_verify — validates the header of a loaded pak save block.
 *
 * The block is **(*handle + 0x28). Its byte +4 must be 0x11 and the
 * checksum of block+4 over 0x40 bytes must equal the word at +0; when
 * `both` is set the checksum of block+0x58 over the length at +0x3C must
 * also equal the word at +0x44. Any failure sets the result to 1. With
 * `del` set, a failure instead deletes the note (pak_note_delete on the
 * object's node at +4, when present) and returns 0. The ROM passes the
 * three arguments in t0, t1 and t2.
 *
 * Native (round 5, U2-ghost-slots): the handle is a PakEntrySlot of the pak entry pool. Its entry's `note` (+4) is the Controller Pak note
 * handle pak_note_delete takes and its `image` (+40) the handle slot of the ghost block (GhostHeader: the format byte, the checksum word, the
 * length of the deflated stream at +0x3C and its checksum at +0x44). Earlier versions took the slot for a PakNoteHandle and the block for a raw
 * payload. pak_block_checksum and pak_note_delete stay registry calls with the N64 addresses of the block bytes and of the note handle.
 *
 * ROM: 0x800C7110 (240 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
#undef pak_note_delete           /* the native function is called directly */
void pak_note_delete(PakNoteHandle *node);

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
    u32 block_n64 = nat_map_n64(block);
    s32 bad = 0;

    if (block->format != 0x11) {
        bad = 1;
        if (del != 0) {
            return fail_delete(entry);
        }
    }
    if ((u32)pak_block_checksum(block_n64 + 4, 0x40u) != block->checksum) {
        bad = 1;
        if (del != 0) {
            return fail_delete(entry);
        }
    }
    if (both == 0) {
        return bad;
    }
    if ((u32)pak_block_checksum(block_n64 + 0x58, block->bytes) == block->stream_sum) {
        return bad;
    }
    if (del != 0) {
        return fail_delete(entry);
    }
    return 1;
}

PPRet pp_thunk_pak_block_verify(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pak_block_verify(ghost_slot_arg(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_block_verify = { "pak_block_verify", 0x800C7110u, "iii", 'i', 32, pp_thunk_pak_block_verify, 'o' };
