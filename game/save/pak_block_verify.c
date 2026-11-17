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
 * ROM: 0x800C7110 (240 bytes)
 */
#include "pp_rt.h"

static s32 fail_delete(u32 handle)
{
    u32 node = pp_ld_u32(pp_ld_u32(handle) + 4);
    if (node != 0)
        pp_call_v(0x800A2680u, "i", "pak_note_delete", 1, pp_ai(node));
    return 0;
}

s32 pp_pak_block_verify(u32 handle, s32 del, s32 both)
{
    u32 obj = pp_ld_u32(handle);
    u32 block = pp_ld_u32(pp_ld_u32(obj + 0x28));
    s32 bad = 0;
    if (pp_ld_u8(block + 4) != 0x11) {
        bad = 1;
        if (del != 0) {
            u32 node = pp_ld_u32(obj + 4);
            if (node != 0)
                pp_call_v(0x800A2680u, "i", "pak_note_delete", 1, pp_ai(node));
            return 0;
        }
    }
    if (pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(block + 4), pp_ai(0x40u)) != pp_ld_u32(block)) {
        bad = 1;
        if (del != 0)
            return fail_delete(handle);
    }
    if (both == 0)
        return bad;
    if (pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(block + 0x58), pp_ai(pp_ld_u32(block + 0x3C)))
        == pp_ld_u32(block + 0x44))
        return bad;
    if (del != 0)
        return fail_delete(handle);
    return 1;
}

PPRet pp_thunk_pak_block_verify(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pak_block_verify(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_block_verify = { "pak_block_verify", 0x800C7110u, "iii", 'i', 32, pp_thunk_pak_block_verify, 'o' };
