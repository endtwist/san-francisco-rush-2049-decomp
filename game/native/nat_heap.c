/*
 * nat_heap.c -- the native heap (nat_heap.h): game/memory/heap_*.c on struct Heap and struct Block.
 */
#include "native/nat_heap.h"
#include <stdlib.h>

#define FREE_HOOKS_MAX 8
static void (*free_hooks[FREE_HOOKS_MAX])(u32 addr, u32 size);
static unsigned nfree_hooks;

void nat_heap_free_hook_add(void (*fn)(u32 addr, u32 size))
{
    unsigned i;

    for (i = 0; i < nfree_hooks; i++) {
        if (free_hooks[i] == fn) {
            return;
        }
    }
    if (nfree_hooks == FREE_HOOKS_MAX) {
        pp_fault("nat_heap_free_hook_add: table full", (u32)nfree_hooks);
    }
    free_hooks[nfree_hooks++] = fn;
}

void nat_heap_payload_release(u32 addr, u32 size)
{
    for (unsigned i = 0; i < nfree_hooks; i++) {
        free_hooks[i](addr, size);
    }
    nat_obj_free_range(addr, size);
}

/* the N64 address a block header stands at: the heap hands out N64 addresses, so a block's place in the address space is part of its state */
static u32 block_n64(const Block *b) { return nat_obj_n64(b); }

void nat_heap_block_release(const Block *b) { nat_heap_payload_release(block_n64(b) + 32, b->size); }

/* the N64 address of a payload pointer or of a handle slot pointer (the heap lookups work on the address space) */
static u32 payload_n64(const void *p) { return nat_map_n64(p); }

void *nat_heap_block_payload(const Block *b) { return nat_map_host(block_n64(b) + 32); }

void *nat_heap_block_record(const Block *b, s32 sid, u32 bytes) { return nat_obj_new_bytes(sid, block_n64(b) + 32, bytes); }

Heap *nat_heap_at(u32 heap_n64) { return (Heap *)nat_obj_at(NAT_SID_Heap, heap_n64); }
u32 nat_heap_n64(const Heap *h) { return nat_obj_n64(h); }

Heap *nat_heap_default(void)
{
    u32 a = heap.default_heap;
    return a ? nat_heap_at(a) : NULL;
}

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds the payload */
Heap *nat_heap_find(const void *payload)
{
    u32 addr = payload_n64(payload);
    Heap *found = NULL;
    for (Heap *h = nat_heap_default(); h; h = h->next)
        if (addr >= block_n64(h->first) && addr < h->end) found = h;
    return found;
}

void *nat_heap_handle_record(HandleSlot *slot, s32 sid)
{
    if (slot->payload != NULL)
        slot->payload = nat_obj_at(sid, payload_n64(slot->payload));
    return slot->payload;
}

/* A payload pointer that points into the slot array of one of the heap's handle tables is a handle: that slot. */
HandleSlot *nat_heap_handle_of(const Heap *h, const void *payload)
{
    const HandleSlot *p = (const HandleSlot *)payload;
    u32 count = (u32)h->tbl_count;
    HandleSlotArray *slots = h->tbl_slots;
    const HeapHandleTable *next = h->tbl_next;

    while (slots != NULL && nat_obj_n64(slots) != 0) {  /* a table whose slots are a record (an imported heap whose tables were not made has none) */
        u32 held = count < sizeof(HandleSlotArray) / sizeof(HandleSlot) ? count : (u32)(sizeof(HandleSlotArray) / sizeof(HandleSlot));   /* the slots the record holds */
        if (p >= &slots->slot[0] && p < &slots->slot[0] + held)
            return &slots->slot[p - &slots->slot[0]];
        if (next == NULL)
            break;
        count = (u32)next->count;
        slots = next->slots;
        next = next->next;
    }
    return NULL;
}

/* heap_block_find @ 0x80095EF4: the block of that tag that holds the payload; a handle (nat_heap_handle_of) stands for the payload its slot holds. */
Block *nat_heap_block_find(Heap *h, const void *payload, s32 tag)
{
    HandleSlot *handle = nat_heap_handle_of(h, payload);
    u32 addr = payload_n64(handle != NULL ? handle->payload : payload);
    Block *b = h->first;
    while (b) {
        if (tag != b->tag || addr < block_n64(b) || (b->next && addr >= block_n64(b->next))) b = b->next;
        else break;
    }
    return b;
}

static Block *new_block(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag)
{
    Block *n = nat_obj_new(NAT_SID_Block, n64);
    n->next = next;
    n->prev = prev;
    n->size = size;
    n->owner = owner;
    n->used = (s8)used;
    n->tag = (s8)tag;
    n->lock = 0;
    n->magic = NAT_HEAP_MAGIC;
    return n;
}

/* the first-fit step of heap_alloc / heap_init (heap_block_alloc @ 0x80097384): the block now in use; `owner` is the handle slot (NULL: none) */
static Block *block_alloc(Heap *heap, u32 size, void *owner, s32 tag)
{
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough", size);
    if (b->size - size >= 64) {
        Block *n = new_block(block_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->used = 1;
    b->owner = owner;
    b->tag = (s8)tag;
    return b;
}

u32 nat_heap_alloc(Heap *h, u32 size) { return block_n64(block_alloc(h ? h : nat_heap_default(), size, NULL, 0)) + 32; }

/* heap_alloc_top @ 0x800CC3C0: the first free block that fits, searched from the end, carved from its high end */
u32 nat_heap_alloc_top(Heap *heap, u32 size)
{
    if (!heap) heap = nat_heap_default();
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->last; b; b = b->prev)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough (top)", size);
    u32 bs = b->size;
    if (bs - size >= 64) {
        Block *n = new_block(block_n64(b) + bs - size, b->next, b, size, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = bs - size - 32;
        b = n;
    } else {
        b->owner = NULL;
        b->used = 1;
        b->tag = 0;
    }
    return block_n64(b) + 32;
}

/* heap_alloc_at @ 0x800A0FDC: a used block whose payload starts at `at` */
void *nat_heap_alloc_at(void *at, u32 size)
{
    u32 addr = payload_n64(at);
    Heap *heap = nat_heap_find(at);
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (addr >= block_n64(b) && (!b->next || addr < block_n64(b->next))) break;
    if (addr != block_n64(b) + 32) {
        u32 before = addr - block_n64(b) - 32;
        u32 bsize = b->size;
        Block *bnext = b->next, *bprev = b->prev;
        if (before < 64) nat_obj_free(b);                /* the new header overwrites part of the old one: the gap joins the block in front */
        Block *n = new_block(addr - 32, bnext, NULL, bsize - before, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        if (before >= 64) {
            n->prev = b;
            b->next = n;
            b->size = bsize - n->size - 32;
        } else {
            n->prev = bprev;
            bprev->next = n;
            bprev->size += before;
        }
        b = n;
    }
    if (b->size - size >= 64) {
        Block *n = new_block(block_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->owner = NULL;
    b->used = 1;
    b->tag = 0;
    return nat_heap_block_payload(b);
}

/* memmove of the payload of one block over another (heap_compact, heap_block_relocate; sizes are multiples of 32): the words of the state, read and
 * written as the game reads them, in the order that is safe for the overlap */
void nat_heap_payload_move(void *dst, const void *src, u32 size)
{
    u32 to = payload_n64(dst);
    u32 from = payload_n64(src);
    u32 words = size >> 2;
    u32 *w = malloc((size_t)(words ? words : 1) * 4);

    if (w == NULL) pp_fault("nat_heap_payload_move: out of host memory", size);
    for (u32 i = 0; i < words; i++) w[i] = nat_peek_u32(from + 4 * i);
    nat_heap_payload_release(from, size);           /* the records of both ranges end: the source bytes move away, the target bytes (a free block, */
    nat_heap_payload_release(to, size);             /* with the moved block's header when they are adjacent) are overwritten */
    for (u32 i = 0; i < words; i++) nat_poke_u32(to + 4 * i, w[i]);
    free(w);
}

/* heap_free @ 0x80095FD8: free and merge with free neighbours (the poison fill of the payload is not state) */
void nat_heap_free(void *payload, s32 tag)
{
    Heap *heap = nat_heap_find(payload);
    Block *block = nat_heap_block_find(heap, payload, tag);
    if (!block) pp_fault("nat_heap_free: no such block", payload_n64(payload));
    nat_heap_block_release(block);
    if (block->owner) ((HandleSlot *)block->owner)->payload = NULL;   /* the handle slot that held the payload */
    Block *next = block->next;
    if (next && !next->used) {
        block->next = next->next;
        if (block->next) block->next->prev = block; else heap->last = block;
        block->size += next->size + 32;
        nat_obj_free(next);
    }
    Block *prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev && !prev->used) {
        prev->next = block->next;
        if (prev->next) prev->next->prev = prev; else heap->last = prev;
        prev->size += block->size + 32;
        nat_obj_free(block);
    }
}

/* heap_block_size @ 0x8009731C */
u32 nat_heap_block_size(const void *payload)
{
    Heap *h = nat_heap_find(payload);
    return nat_heap_block_find(h, payload, 0)->size;
}

/* heap_init @ 0x800E7B44 */
Heap *nat_heap_init(u32 heap_n64, u32 end_n64, u16 count, u16 a)
{
    Heap *h = nat_obj_new(NAT_SID_Heap, heap_n64);
    h->magic = NAT_HEAP_MAGIC;
    h->next = NULL;
    h->end = end_n64;
    u32 first = (heap_n64 + 67) & ~31u;
    Block *b = new_block(first, NULL, NULL, end_n64 - first - 32, 0, NULL, 0);
    h->first = h->last = b;
    h->tbl_count = count;                                /* heap_init(heap, count, a): the first table's slot count, the handle limit */
    h->max_handles = a;
    h->tbl_next = NULL;
    if (count > 0) {
        if (count > sizeof(HandleSlotArray) / sizeof(HandleSlot)) pp_fault("nat_heap_init: more handle slots than a HandleSlotArray holds", count);
        h->tbl_slots = nat_heap_block_record(block_alloc(h, (u32)count * 4, NULL, 1), NAT_SID_HandleSlotArray, (u32)count * 4);   /* zeroed: every slot free */
    } else {
        h->tbl_slots = NULL;
    }
    return h;
}

void nat_heap_bytes(u32 at, u8 *dst, u32 n)
{
    for (u32 i = 0; i < n; i++)
        dst[i] = (u8)(nat_peek_u32((at + i) & ~3u) >> (24 - 8 * ((at + i) & 3u)));
}

/* ---- typed allocation (nat_heap.h) */
void *pp_heap_alloc(Heap *heap, u32 size);       /* memory/heap_alloc.c */
void *pp_heap_alloc_top(Heap *heap, u32 size);   /* memory/heap_alloc_top.c */

void *nat_heap_alloc_bytes(Heap *h, u32 size) { return pp_heap_alloc(h, size); }
void *nat_heap_alloc_top_bytes(Heap *h, u32 size) { return pp_heap_alloc_top(h, size); }

/* The record arrays made over payloads: one contiguous host array per allocation, which the payload release ends. */
#define RECORD_ARRAYS_MAX 256
static struct { u32 n64, size; void *host; } record_arrays[RECORD_ARRAYS_MAX];
static unsigned nrecord_arrays;

static void record_arrays_release(u32 addr, u32 size)
{
    for (unsigned i = 0; i < nrecord_arrays;) {
        if (record_arrays[i].n64 >= addr && record_arrays[i].n64 < addr + size) {
            nat_foreign_remove(record_arrays[i].host);
            free(record_arrays[i].host);
            record_arrays[i] = record_arrays[--nrecord_arrays];
        } else {
            i++;
        }
    }
}

void *nat_heap_alloc_records(Heap *h, s32 sid, u32 count, u32 n64_stride)
{
    const NatStruct *st = &nat_structs[sid];
    void *payload = pp_heap_alloc(h, count * n64_stride);
    u32 at = payload_n64(payload);
    void *records = calloc(count ? count : 1, st->native_size);

    if (records == NULL) pp_fault("nat_heap_alloc_records: out of host memory", count);
    if (nrecord_arrays == RECORD_ARRAYS_MAX) pp_fault("nat_heap_alloc_records: table full", count);
    nat_heap_free_hook_add(record_arrays_release);
    nat_foreign_add(at, count * n64_stride, records, count * st->native_size, n64_stride, st->native_size, st->name);
    record_arrays[nrecord_arrays].n64 = at;
    record_arrays[nrecord_arrays].size = count * n64_stride;
    record_arrays[nrecord_arrays].host = records;
    nrecord_arrays++;
    return records;
}

void *heap_payload_align(void *payload, u32 add, u32 mask)
{
    u32 at = payload_n64(payload);
    return (u8 *)payload + (((at + add) & ~mask) - at);
}

u32 heap_payload_origin(const void *p)
{
    if (nat_heap_find(p) == NULL) pp_fault("heap_payload_origin: not a heap payload", 0);
    return payload_n64(p);
}

#define OVERLAY_REGION_ORIGIN 0x8038A400u   /* the overlay region block's payload in the original */
void *overlay_region(void) { return nat_map_host(OVERLAY_REGION_ORIGIN); }

void nat_foreign_add_payload(void *payload, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what)
{
    nat_foreign_add(payload_n64(payload), size, host, host_size, elem_n64, elem_host, what);
}
