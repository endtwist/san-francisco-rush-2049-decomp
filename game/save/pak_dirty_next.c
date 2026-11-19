/*
 * pak_dirty_next — finds the first run of dirty 32-byte blocks of a note image.
 *
 * h -> note n; the image is the payload that the heap handle slot n->enabled holds (word 0 = buf), n->length the file size, the dirty
 * bitmap follows at buf + length. Returns 0 when the note has no image. Otherwise *len = 0 and the bitmap is walked byte by byte for
 * the file entry's bitmap length (paks[port].file_bitmap[file] bytes); an all-clean byte does not end a run. The first set bit
 * starts the run (*off = its byte offset in the image, *ptr = buf + *off, *len = 1) and each following set bit adds one; the first
 * clear bit after it ends the search. The result is *len = blocks * 32 and a return of 1 when it is not zero. The outputs are
 * read back each time round (they may alias the bitmap).
 *
 * Native: the handle is a PakNoteHandle, the outputs are u32 pointers; the bitmap bytes are the heap payload (nat_peek_u32).
 * A port outside the four records or a file outside the 16 entries is a fault (NAT_AT).
 *
 * ROM: 0x800A1C6C (360 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef pak_dirty_next   /* rom_calls.h: the registry call macro of this function */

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
    int found = 0;

    if (n->enabled == 0) {
        return 0;
    }
    *len = 0;
    bitmap = nat_peek_u32((u32)n->enabled) + n->length;
    count = NAT_AT(NAT_AT(paks, n->port).file_bitmap, n->file);
    for (byte = 0; byte < count && !found; byte++) {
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
                found = 1;
                break;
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
