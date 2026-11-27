/*
 * heap_image.h -- the native heap arenas (game/native/nat_heap.h) made from an RDRAM image and written back into one: the test-side import and export
 * of heap_test and platform_test (the serializer's own import / export of arenas is the importer's: native_ser.c).
 *
 *   heap_image_import(img, origin)   the heap whose header the image holds at `origin`: its arena is the image's bytes [origin, end), its block chain
 *                                    the headers of the image, its first handle table's slot array a record over its block (slots as the image holds
 *                                    them only when the record codec is set: the tests start with free slots)
 *   heap_image_export(img)           every arena's bytes into the image at its origin
 *   heap_image_place(v)              the arena byte of the original's address v
 */
#ifndef HEAP_IMAGE_H
#define HEAP_IMAGE_H
#include <string.h>
#include "native/nat_heap.h"

#define HEAP_IMAGE_PHYS(a) ((a) & 0x1FFFFFFFu)

static u32 heap_image_rd32(const u8 *img, u32 a) { const u8 *p = img + HEAP_IMAGE_PHYS(a); return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

static Heap *heap_image_import(const u8 *img, u32 origin)
{
    u32 end = heap_image_rd32(img, origin + 16);
    Heap *h = nat_heap_create(origin, end);
    Block *prev = NULL;
    u32 slots = heap_image_rd32(img, origin + 28);

    memcpy(h->arena, img + HEAP_IMAGE_PHYS(origin), end - origin);
    h->magic = heap_image_rd32(img, origin);
    h->next = NULL;
    h->end = end;
    h->max_handles = (u16)(heap_image_rd32(img, origin + 20) >> 16);
    h->tbl_count = (s32)heap_image_rd32(img, origin + 24);
    h->tbl_next = NULL;
    h->first = NULL;
    for (u32 b = heap_image_rd32(img, origin + 8); b != 0; b = heap_image_rd32(img, b + 4)) {
        const u8 *hd = img + HEAP_IMAGE_PHYS(b);
        Block *n = nat_heap_block_new(h, b - origin, NULL, prev, heap_image_rd32(img, b + 12), (s8)hd[20], NULL, (s8)hd[21]);
        n->lock = hd[22];
        n->magic = heap_image_rd32(img, b);
        if (prev != NULL) prev->next = n; else h->first = n;
        prev = n;
    }
    h->last = prev;
    h->tbl_slots = slots != 0 ? (HandleSlotArray *)nat_heap_record_reuse(NAT_SID_HandleSlotArray, nat_heap_place(h, slots - origin), (u32)h->tbl_count * 4u) : NULL;
    return h;
}

static void heap_image_export(u8 *img)
{
    for (unsigned i = 0; nat_heap_nth(i) != NULL; i++) {
        Heap *h = nat_heap_nth(i);
        memcpy(img + HEAP_IMAGE_PHYS(h->origin), h->arena, nat_heap_end_pos(h));
    }
}

static void *heap_image_place(u32 v)
{
    for (unsigned i = 0; nat_heap_nth(i) != NULL; i++) {
        Heap *h = nat_heap_nth(i);
        if (v >= h->origin && v < h->end) return nat_heap_place(h, v - h->origin);
    }
    return NULL;
}
#endif
