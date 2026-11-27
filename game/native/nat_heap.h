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
 * heap_handle_alloc, heap_system_init, and heap_poison (freed bytes are not state): game/memory has them.
 *
 * Handles. A handle table is {count, slots, next}: the first is the heap header's own members (tbl_count, tbl_slots, tbl_next), a later one a
 * HeapHandleTable record. Its slots are a HandleSlotArray record made over the tag 1 block allocated for them; a handle is a pointer to one
 * HandleSlot of it, whose payload is the block the handle names (NULL: a free slot). A block allocated through a handle has the slot as its owner
 * (Block.owner): heap_free clears the slot, heap_compact and heap_block_relocate point it at the moved payload.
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
/* a new record of type `sid` over the payload of block b (zeroed), holding its first `bytes` bytes (nat_obj_new_bytes): what the game builds in a block it allocated */
void *nat_heap_block_record(const Block *b, s32 sid, u32 bytes);
/* The payload of a handle as a record of type `sid`: the slot names that record from here on (made from the payload's bytes when the slot names none of
 * that type yet: what the original's code reads in place, a note image read as a profile block or a ghost block). NULL for a free slot. */
void *nat_heap_handle_record(HandleSlot *slot, s32 sid);
/* the slot a payload pointer names when it is a handle (a slot of one of the heap's handle tables), else NULL */
HandleSlot *nat_heap_handle_of(const Heap *h, const void *payload);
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
/* n bytes of the game heap from N64 address `at` on, as the game's memory holds them now (in image order): a block header from its Block object, payload
 * bytes from the object or the residue that holds them. For a read the original makes past the end of a payload into what follows it (the rest of the
 * block, the next block's header and payload): road_data_load.c, a route point past the last route list. */
void nat_heap_bytes(u32 at, u8 *dst, u32 n);

/* Typed allocation: the payload as host memory the caller indexes directly (no address). */
void *nat_heap_alloc_bytes(Heap *h, u32 size);                                /* heap_alloc: the payload as `size` bytes */
void *nat_heap_alloc_top_bytes(Heap *h, u32 size);                            /* heap_alloc_top: the same, at the top of the heap */
/* heap_alloc of count * n64_stride bytes, the payload as `count` contiguous records of struct `sid` (zeroed): element k is ((T *)p)[k] */
void *nat_heap_alloc_records(Heap *h, s32 sid, u32 count, u32 n64_stride);
/* the place in the same payload that the original's (address + add) & ~mask names (an aligned buffer inside a block) */
void *heap_payload_align(void *payload, u32 add, u32 mask);
/* the original's address of the byte p points at inside a heap payload (the heap's own placement): the value the original stores in its data
 * (relocated resource words, record keys); a fault for a pointer that is in no payload */
u32 heap_payload_origin(const void *p);
/* the payload of the overlay region block (0x8038A400, 0x30F80 bytes in the original) for heap_alloc_at / heap_free */
void *overlay_region(void);
/* ---- the heap arena
 * A heap is an arena: its bytes [origin, end) of the original's memory are one host byte array (Heap.arena, big-endian as the original holds
 * them) and a block is named by its position, the offset of its 32-byte header from the heap's origin (Block.pos). The allocator works on
 * positions in the original's first-fit order with the original's sizes, so every block lands where the original's does; its header bytes are
 * written into the arena too, so a read that runs past a payload into the next header sees what the original's does. A payload is arena bytes:
 * never cleared, so a new allocation sees the bytes the place held, and a pointer into a freed payload keeps naming those bytes. Typed records
 * over a payload (nat_heap_alloc_records, nat_heap_block_record, NAT_RECORD_REUSE) are host records of the block, made from its bytes and ended
 * by the payload release. The original's address of a place is a value only (heap_payload_origin): origin + position. No production code
 * names a heap place by an address. */
Heap *nat_heap_create(u32 origin, u32 end_origin);                       /* the arena of a heap whose header the original keeps at `origin` (heap_system_init's constants): header record + arena; heap_init fills the members */
u32 nat_heap_block_pos(const Block *b);                                  /* the block's position: its header offset from the heap's origin */
Heap *nat_heap_of_block(const Block *b);                                 /* the heap the block belongs to */
/* a block header at position pos of heap h with those members (heap_block_new, the header heap_compact / heap_block_relocate / heap_alloc_at write) */
Block *nat_heap_block_new(Heap *h, u32 pos, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);
void nat_heap_block_drop(Block *b);                                      /* a header that a merge or a header written over it ends (its bytes become payload bytes) */
void nat_heap_block_sync(Block *b);                                      /* write the header members into the arena bytes (after a member store) */
u8 *nat_heap_place(Heap *h, u32 pos);                                    /* the arena byte at position pos */
u32 nat_heap_pos_of(const Heap *h, const void *p);                       /* the position of an arena byte (a payload or header place) */
Block *nat_heap_block_holding(Heap *h, const void *p);                   /* the block whose header or payload holds the arena byte p (NULL: none) */
u32 nat_heap_end_pos(const Heap *h);                                     /* the arena's size: end - origin */
/* the place a pointer into a payload names after the payload is freed: the same arena bytes (records over the block end, their bytes stay) */
void *nat_heap_stale_place(const void *p);

/* nat_foreign_add by the payload a foreign array lies over (hw_dma_init: pi_requests over its request block) */
void nat_foreign_add_payload(void *payload, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what);
#endif
