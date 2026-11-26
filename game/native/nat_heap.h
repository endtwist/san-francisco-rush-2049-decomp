/*
 * nat_heap.h -- the native heap: the game's heap functions (game/memory/heap_*.c) on native Heap and Block structs.
 *
 * The game heap is a first-fit block allocator. Every block has a 32-byte header (magic, neighbours, size, owner, flags) in
 * front of its payload. Here the headers are native objects (struct Block, struct Heap of types.h, registered in the address
 * map by nat_obj_at / nat_obj_new) and the neighbours are typed pointers. Allocation still answers in N64 addresses and
 * answers the same address the game's allocator would, so the fixed-address blocks of the state model (and the recorded
 * return values of diffcheck) stay valid; the payload itself is not an object here: a payload that has a record type is made by
 * nat_obj_new(sid, address), one that holds a resource is made by the loaders (nat_res.h).
 *
 * Mirrored, one for one: heap_alloc, heap_alloc_top, heap_alloc_at, heap_free (and heap_free_locked: the lock is not modelled),
 * heap_block_size, heap_find, heap_block_find, heap_block_alloc (the first-fit step of heap_alloc and heap_init).
 * Not mirrored: heap_compact and heap_block_relocate (they move payload bytes: they need object relocation in the address map),
 * heap_handle_alloc and the handle tables, heap_system_init, and heap_poison (freed bytes are not state). The plan lists them.
 */
#ifndef NAT_HEAP_H
#define NAT_HEAP_H
#include "native/types.h"
#include "native/nat.h"

#define NAT_HEAP_MAGIC 0xFEDCBA98u
#define NAT_DEFAULT_HEAP_PTR 0x801527C8u      /* g_heap.default_heap */

Heap *nat_heap_at(u32 heap_n64);              /* the heap header object at that address; its block chain is made with it */
Heap *nat_heap_default(void);                 /* the heap the pointer holds */
u32 nat_heap_n64(const Heap *h);
/* A payload is the bytes of one allocation: `void *` is the host pointer the address map gives for the payload's N64 address (a
 * run of the residue, or the object a loader made over those bytes). A handle slot (an address inside a handle table's slot array)
 * is accepted wherever a payload is: the lookups follow it to the payload it holds. */
Heap *nat_heap_find(const void *payload);     /* heap_find: the last heap whose [first block, end) holds the payload, or NULL */
Block *nat_heap_block_find(Heap *h, const void *payload, s32 tag);   /* heap_block_find: the block of that tag that holds the payload (NULL: none) */
void *nat_heap_block_payload(const Block *b); /* the payload of a block (its address + 32) */
void nat_heap_payload_move(void *dst, const void *src, u32 size);   /* memmove of one payload over another (compaction) */
u32 nat_heap_alloc(Heap *h, u32 size);        /* heap_alloc: payload N64 address (h NULL: the default heap) */
u32 nat_heap_alloc_top(Heap *h, u32 size);    /* heap_alloc_top */
void *nat_heap_alloc_at(void *at, u32 size);  /* heap_alloc_at: the payload that starts at `at` (the address the block is claimed at) */
void nat_heap_free(void *payload, s32 tag);   /* heap_free */
u32 nat_heap_block_size(const void *payload); /* heap_block_size */
/* heap_init: the header at heap_n64 with its end address at +16 already set by the caller (as the game does) */
/* called with the payload range of a block that heap_free (or a payload move / resize: nat_heap_payload_release) releases (objects made from the bytes of a block, such as the font metrics, are dropped); NULL: none */
void nat_heap_free_hook_add(void (*fn)(u32 addr, u32 size));   /* every hook added stays (added once per function) */
/* The payload bytes [addr, addr + size) of a block leave it (heap_free, the source and target of a payload move, the part a resize gives up): the free hooks
 * run and every native object registered in the range is released (nat_obj_free_range). The original only reuses the bytes; the records made over them end
 * here. Foreign entries (nat_foreign_add) stay their owners' to remove. */
void nat_heap_payload_release(u32 addr, u32 size);
void nat_heap_block_release(const Block *b);   /* nat_heap_payload_release of the whole payload of block b */
Heap *nat_heap_init(u32 heap_n64, u32 end_n64, u16 count, u16 a);

/* The game's allocator (memory/heap_alloc.c: heap_alloc under the heap lock, h NULL: the default heap) with the payload as the game code uses it:
 *   heap_alloc_payload(h, size)        the native pointer of the payload's place (the bytes are the residue's, or a loader's object over them)
 *   heap_alloc_record(h, sid, size)    the payload as the record of struct `sid` that starts it (the record of a table's first entry: nat_table.h) */
u32 pp_heap_alloc(Heap *heap, u32 size);
static inline void *heap_alloc_payload(Heap *h, u32 size)
{
    return nat_map_host(pp_heap_alloc(h, size));
}
static inline void *heap_alloc_record(Heap *h, s32 sid, u32 size)
{
    return nat_obj_at(sid, pp_heap_alloc(h, size));
}
/* n bytes of the game heap from N64 address `at` on, as the game's memory holds them now (in image order): a block header from its Block object, payload
 * bytes from the object or the residue that holds them. For a read the original makes past the end of a payload into what follows it (the rest of the
 * block, the next block's header and payload): road_data_load.c, a route point past the last route list. */
void nat_heap_bytes(u32 at, u8 *dst, u32 n);
#endif
