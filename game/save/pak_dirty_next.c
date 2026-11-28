/*
 * pak_dirty_next — finds the first run of dirty 32-byte blocks of a note image.
 *
 * `h` is the handle of a pak note; its dirty bitmap follows the file bytes of its image. Returns 0 when the note has no image. Otherwise *len
 * starts at 0 and the bitmap is walked byte by byte for the port's file bitmap length; an all-clean byte does not end a run. The first set bit
 * starts the run (*off = its byte offset in the image, *len = 1), each following set bit adds one, and the first clear bit after it ends the
 * search. The result is *len = blocks * 32, and a return of 1 when that is not zero. (The original also gave the run's address in the image,
 * image + *off, through a third output; callers here use the offset.) A port outside the four records or a file outside the 16 entries is a fault.
 *
 * ROM: 0x800A1C6C (360 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "save/pak_note_image.h"

s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off)
{
    PakNote *n = h->note;
    const u8 *bitmap;
    u32 byte;
    u32 count;

    if (n->image_handle == NULL) {
        return 0;
    }
    *len = 0;
    bitmap = pak_note_dirty_bitmap(n);
    count = ARRAY_AT(ARRAY_AT(paks, n->port).file_bitmap, n->file);
    for (byte = 0; byte < count; byte++) {
        u8 bits = bitmap[byte];
        u32 bit;

        if (bits == 0) {
            continue;
        }
        for (bit = 0; bit < 8; bit++) {
            u32 run = *len;

            if (bits & (1u << bit)) {
                if (run == 0) {
                    *off = ((byte << 3) + bit) << 5;
                    *len = 1;
                } else {
                    *len = run + 1;
                }
            } else if (run != 0) {
                *len = run << 5;
                return 1;
            }
        }
    }
    *len <<= 5;
    return *len != 0;
}
