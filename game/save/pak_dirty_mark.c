/*
 * pak_dirty_mark — sets or clears the dirty bits of a range of a note image.
 *
 * `h` is the handle of a pak note; `off` and `len` are a byte range of its image (the file bytes). The dirty bitmap follows the file bytes, one bit
 * per 32-byte block. The blocks from off >> 5 to (off + len - 1) >> 5 get the bit set (set != 0) or cleared; an empty range changes nothing. As in
 * the original, the bitmap byte of a block is the byte at the image's length plus block / 8 with no bound: a block past the bitmap's bytes changes the
 * heap byte its offset names (the image is a heap payload: pak_note_image_get / pak_note_image_put).
 *
 * ROM: 0x800A1DD4 (192 bytes)
 */
#include "native/types.h"
#include "save/pak_note_image.h"

void pak_dirty_mark(PakNoteHandle *h, u32 off, u32 len, s32 set)
{
    PakNote *n = h->note;
    u32 last = (off + len - 1u) >> 5;
    u32 k = off >> 5;

    if (last < k) {
        return;
    }
    for (; k <= last; k++) {
        u32 at = n->length + (k >> 3);   /* the bitmap byte of block k: the bitmap follows the file bytes */
        u8 byte;

        pak_note_image_get(n, at, &byte, 1);
        if (set != 0) {
            byte = (u8)(byte | (1u << (k & 7u)));
        } else {
            byte = (u8)(byte & ~(1u << (k & 7u)));
        }
        pak_note_image_put(n, at, &byte, 1);
    }
}
