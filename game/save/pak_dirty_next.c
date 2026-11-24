/*
 * pak_dirty_next — finds the first run of dirty 32-byte blocks of a note image.
 *
 * `h` is the handle of a pak note; its image is the heap payload that the note's `enabled` handle holds, and the dirty bitmap
 * follows the file bytes. Returns 0 when the note has no image. Otherwise *len starts at 0 and the bitmap is walked byte by byte
 * for the port's file bitmap length; an all-clean byte does not end a run. The first set bit starts the run (*off = its byte offset
 * in the image, *ptr = the image address plus *off, *len = 1), each following set bit adds one, and the first clear bit after it
 * ends the search. The result is *len = blocks * 32, and a return of 1 when that is not zero. The outputs are read back each
 * time round (they may alias the bitmap). A port outside the four records or a file outside the 16 entries is a fault.
 *
 * ROM: 0x800A1C6C (360 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off, u32 *ptr);

static u8 image_get(u32 a)
{
    return (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
}

s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off, u32 *ptr)
{
    const PakNote *n = h->note;
    u32 bitmap;
    u32 byte;
    u32 count;

    if (n->enabled == 0) {
        return 0;
    }
    *len = 0;
    bitmap = nat_peek_u32((u32)n->enabled) + n->length;
    count = NAT_AT(NAT_AT(paks, n->port).file_bitmap, n->file);
    for (byte = 0; byte < count; byte++) {
        u8 bits = image_get(bitmap + byte);
        u32 bit;

        if (bits == 0) {
            continue;
        }
        for (bit = 0; bit < 8; bit++) {
            u32 run = *len;

            if (bits & (1u << bit)) {
                if (run == 0) {
                    u32 o = ((byte << 3) + bit) << 5;

                    *off = o;
                    *ptr = o + nat_peek_u32((u32)n->enabled);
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

PPRet pp_thunk_pak_dirty_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pak_dirty_next((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i), (u32 *)nat_ptr(a[1].v.i),
                              (u32 *)nat_ptr(a[2].v.i), (u32 *)nat_ptr(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_pak_dirty_next = { "pak_dirty_next", 0x800A1C6Cu, "iiii", 'i', 32, pp_thunk_pak_dirty_next, 'h' };
