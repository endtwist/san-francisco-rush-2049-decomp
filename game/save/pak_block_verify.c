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
 * Native: the handle is a PakNoteHandle -> PakNote (prev +4: the node, bound +40: the handle slot of the block); the block is the note's
 * image, a heap payload read word by word through nat_peek_u32 (it is a profile, a ghost or a circuit-code image: not one record type,
 * the same payload view as pak_dirty_next). pak_block_checksum and pak_note_delete stay registry calls with the N64 addresses.
 *
 * ROM: 0x800C7110 (240 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

s32 pp_pak_block_verify(PakNoteHandle *handle, s32 del, s32 both);

static u8 image_byte(u32 a)
{
    return (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
}

/* pak_note_delete on the note's node, when it has one; the verify result of a failure with `del` set */
static s32 fail_delete(const PakNote *note)
{
    if (note->prev != NULL) {
        pak_note_delete(nat_map_n64(note->prev));
    }
    return 0;
}

s32 pp_pak_block_verify(PakNoteHandle *handle, s32 del, s32 both)
{
    const PakNote *obj = handle->note;
    u32 block = nat_peek_u32(obj->bound);
    s32 bad = 0;

    if (image_byte(block + 4) != 0x11) {
        bad = 1;
        if (del != 0) {
            return fail_delete(obj);
        }
    }
    if ((u32)pak_block_checksum(block + 4, 0x40u) != nat_peek_u32(block)) {
        bad = 1;
        if (del != 0) {
            return fail_delete(obj);
        }
    }
    if (both == 0) {
        return bad;
    }
    if ((u32)pak_block_checksum(block + 0x58, nat_peek_u32(block + 0x3C)) == nat_peek_u32(block + 0x44)) {
        return bad;
    }
    if (del != 0) {
        return fail_delete(obj);
    }
    return 1;
}

PPRet pp_thunk_pak_block_verify(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pak_block_verify((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_block_verify = { "pak_block_verify", 0x800C7110u, "iii", 'i', 32, pp_thunk_pak_block_verify, 'o' };
