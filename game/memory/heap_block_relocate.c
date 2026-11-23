/*
 * heap_block_relocate — moves one movable block into an earlier free block.
 *
 * Under the heap lock it finds the heap and block for addr. It then scans the
 * heap from the first block for a free block that is at least as big as the
 * block (or the free block directly in front of it). If none is found it
 * returns. Otherwise it copies the header fields and moves the payload with
 * memmove, points the owner's handle slot at the new payload, splits off any
 * remainder of 64 bytes or more as a free block, and frees the old block with
 * heap_free. This is the same move heap_compact performs for each block.
 *
 * ROM: 0x800CB9D0 (516 bytes)
 *
 * Native: heap and blocks are the Heap / Block objects (pp_heap_find / heap_block_find on the payload pointer, the payload move is a
 * memmove between the two payloads, the final heap_free takes the payload). The owner is the handle slot: its word is written as an N64 word
 * (a slot array is a heap block without a record type). A block without an owner (the original wrote through address 0) is not
 * movable: that write is left out. The old header of an adjacent block is dropped from the model when the split header overlaps it.
 * Never called in the 22 sessions.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
void heap_free(void *payload, s32 tag);
Heap *pp_heap_find(const void *payload);   /* heap_find.c */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag);   /* heap_block_find.c */

void pp_heap_block_relocate(void *payload);

/* heap_block_relocate @ 0x800CB9D0: the block holding `payload` moves into the first free block that fits (or the free block just in
 * front of it), its handle slot follows, and the old block is freed. */
void pp_heap_block_relocate(void *payload)
{
    Heap *heap;
    Block *old;
    Block *after;
    Block *b;
    Block *next = NULL;
    Block *n;
    s32 adjacent = 0;
    u32 size;
    u32 used;

    nat_heap_lock_take();
    heap = pp_heap_find(payload);
    old = heap_block_find(heap, payload, 0);
    after = old->next;
    for (b = heap->first; b != NULL; b = next) {
        if (b == old) {
            b = NULL;
            break;
        }
        if (b->used != 0) {
            next = b->next;
        } else {
            if (b->size >= old->size)
                break;
            next = b->next;
            if (old == next) {
                adjacent = 1;
                break;
            }
        }
    }
    if (b == NULL) {
        nat_heap_lock_give();
        return;
    }
    b->owner = old->owner;
    if (b->owner != NULL)
        nat_poke_u32(nat_map_n64(b->owner), nat_map_n64(nat_heap_block_payload(b)));
    b->used = 1;
    b->tag = old->tag;
    b->lock = old->lock;
    size = old->size;
    old->owner = NULL;
    nat_heap_payload_move(nat_heap_block_payload(b), nat_heap_block_payload(old), old->size);
    if (adjacent || b->size - size >= 64) {
        u32 n_at = nat_obj_n64(b) + size + 32;
        Block *n_next = adjacent ? after : b->next;

        if (adjacent) {
            nat_obj_free(old);          /* its header bytes are payload bytes now */
            old = NULL;
        }
        n = (Block *)nat_obj_new(NAT_SID_Block, n_at);
        n->next = n_next;
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        n->prev = b;
        used = adjacent ? 0 : size + 32;
        n->size = b->size - used;
        n->owner = NULL;
        n->used = (s8)adjacent;
        n->tag = 0;
        n->lock = 0;
        n->magic = NAT_HEAP_MAGIC;
        b->next = n;
        b->size = size;
        if (adjacent)
            old = n;
    }
    heap_free(nat_heap_block_payload(old), 0);
    nat_heap_lock_give();
}

PPRet pp_thunk_heap_block_relocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_relocate(nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_heap_block_relocate = { "heap_block_relocate", 0x800CB9D0u, "i", 'v', 32, pp_thunk_heap_block_relocate, 'g' };
