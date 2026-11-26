/*
 * pak_dirty_mark — sets or clears the dirty bits of an address range of a note image.
 *
 * `h` is the handle of a pak note. The image is the heap payload that the note's image handle holds; the note's `length` is the
 * file size and the dirty bitmap follows the file bytes, one bit per 32-byte block. The blocks from (addr - image) >> 5 to
 * (addr + len - image - 1) >> 5 get the bit set (set != 0) or cleared; an empty range changes nothing.
 *
 * ROM: 0x800A1DD4 (192 bytes)
 */
#include "native/types.h"
#include "native/nat.h"

void pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set);

static u8 image_get(u32 a)
{
    return (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
}

static void image_set(u32 a, u8 v)
{
    u32 sh = 24 - 8 * (a & 3u);
    u32 w = nat_peek_u32(a & ~3u);

    nat_poke_u32(a & ~3u, (w & ~(0xFFu << sh)) | ((u32)v << sh));
}

void pak_dirty_mark(PakNoteHandle *h, u32 addr, u32 len, s32 set)
{
    const PakNote *n = h->note;
    u32 buf = nat_map_n64(n->image_handle->payload);
    u32 bitmap = buf + n->length;
    u32 last = (addr + len - buf - 1u) >> 5;
    u32 k = (addr - buf) >> 5;

    if (last < k) {
        return;
    }
    for (; k <= last; k++) {
        u32 p = (k >> 3) + bitmap;

        if (set != 0) {
            image_set(p, (u8)(image_get(p) | (1u << (k & 7u))));
        } else {
            image_set(p, (u8)(image_get(p) & ~(1u << (k & 7u))));
        }
    }
}
