/*
 * pak_dirty_mark — sets or clears the dirty bits of a range of a note image.
 *
 * `h` is the handle of a pak note; `off` and `len` are a byte range of its image (the file bytes). The dirty bitmap follows the file bytes, one bit
 * per 32-byte block. The blocks from off >> 5 to (off + len - 1) >> 5 get the bit set (set != 0) or cleared; an empty range changes nothing. A bit
 * outside the bitmap (the original wrote whatever lay past it) is a fault.
 *
 * ROM: 0x800A1DD4 (192 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "save/pak_note_image.h"

void pak_dirty_mark(PakNoteHandle *h, u32 off, u32 len, s32 set)
{
    PakNote *n = h->note;
    u8 *bitmap = pak_note_dirty_bitmap(n);
    u32 bytes = NAT_AT(NAT_AT(paks, n->port).file_bitmap, n->file);
    u32 last = (off + len - 1u) >> 5;
    u32 k = off >> 5;

    if (last < k) {
        return;
    }
    for (; k <= last; k++) {
        u32 p = k >> 3;

        if (p >= bytes) {
            pp_fault("pak_dirty_mark: block outside the dirty bitmap", k);
        }
        if (set != 0) {
            bitmap[p] = (u8)(bitmap[p] | (1u << (k & 7u)));
        } else {
            bitmap[p] = (u8)(bitmap[p] & ~(1u << (k & 7u)));
        }
    }
}
