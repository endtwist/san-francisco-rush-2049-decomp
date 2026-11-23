/*
 * heap_compact — reclaims unreferenced blocks and packs movable blocks down.
 *
 * Under the heap lock it makes two passes over a heap (0 selects the default
 * heap at 0x801527C8). Pass 1 frees every used block that has no owner slot,
 * no lock count and tag 0 (so a plain heap_alloc block survives only while it
 * is locked or tagged). Pass 2 takes each used, unlocked block that has an
 * owner slot, looks for a free block earlier in the heap that is big enough
 * (or directly in front of it), moves the payload there with memmove, writes
 * the new payload address through the owner slot, splits off a remainder of 64
 * bytes or more as a free block, and frees the old block. The file includes a
 * private copy of heap_resolve_arg (0x800A51D8).
 *
 * ROM: 0x800A51E0 (680 bytes)
 * ROM: none (C helper)  heap_resolve_arg_compact
 * Native: Heap and Block are the native records of the spec (typed first, last, next, prev); heap_free takes the payload pointer, the
 * payload move is a memmove between the two payloads (nat_copy), the heap lock is the host lock; the owner slot (a handle table word)
 * is written as an N64 word.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
void heap_free(void *payload, s32 tag);

void pp_heap_compact(Heap *hint);

/* heap_compact @ 0x800A51E0. `hint` NULL selects the default heap (heap_resolve_arg_compact @ 0x800A51D8). A header the callee
 * heap_free merged away has its magic overwritten, which is how `after` is tested for survival. */
void pp_heap_compact(Heap *hint)
{
    Heap *heap;
    Block *block;
    Block *cursor;
    Block *after;
    Block *tail;
    Block *previous;
    Block *next;
    s32 adjacent;
    u32 size;
    u32 difference;
    nat_heap_lock_take();
    heap = hint != NULL ? hint : nat_heap_default();
    block = heap->first;
    while (block != NULL) {
        if (block->used && !block->lock && block->owner == NULL && !block->tag) {
            heap_free(nat_heap_block_payload(block), 0);
            block = heap->first;
        }
        block = block->next;
    }
    block = heap->first;
    while (block != NULL) {
        after = block->next;
        if (block->used && block->owner != NULL && !block->lock) {
            cursor = heap->first;
            adjacent = 0;
            next = NULL;
            while (cursor != NULL) {
                if (cursor == block) {
                    cursor = NULL;
                    break;
                }
                if (cursor->used) {
                    next = cursor->next;
                } else {
                    if (cursor->size >= block->size)
                        break;
                    next = cursor->next;
                    if (block == next) {
                        adjacent = 1;
                        break;
                    }
                }
                cursor = next;
            }
            if (cursor != NULL) {
                cursor->owner = block->owner;
                nat_poke_u32(nat_map_n64(cursor->owner), nat_obj_n64(cursor) + 32);
                cursor->used = 1;
                cursor->tag = block->tag;
                cursor->lock = block->lock;
                size = block->size;
                block->owner = NULL;
                nat_heap_payload_move(nat_heap_block_payload(cursor), nat_heap_block_payload(block), block->size);
                if (adjacent || cursor->size - size >= 64) {
                    tail = (Block *)nat_obj_new(NAT_SID_Block, nat_obj_n64(cursor) + size + 32);
                    tail->next = adjacent ? after : cursor->next;
                    if (tail->next != NULL)
                        tail->next->prev = tail;
                    else
                        heap->last = tail;
                    tail->prev = cursor;
                    difference = adjacent ? 0 : size + 32;
                    tail->size = cursor->size - difference;
                    tail->owner = NULL;
                    tail->used = (s8)adjacent;
                    tail->tag = 0;
                    tail->lock = 0;
                    tail->magic = NAT_HEAP_MAGIC;
                    cursor->next = tail;
                    cursor->size = size;
                    if (adjacent)
                        block = tail;
                }
                previous = block->prev;
                heap_free(nat_heap_block_payload(block), 0);
                if (after == NULL || after->magic != NAT_HEAP_MAGIC) {
                    if (block->magic != NAT_HEAP_MAGIC)
                        after = previous->next;
                    else
                        after = block->next;
                }
            }
        }
        block = after;
    }
    nat_heap_lock_give();
}

PPRet pp_thunk_heap_compact(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_heap_compact(a[0].v.i ? nat_heap_at(a[0].v.i) : NULL);
    return r;
}
const PPPortInfo pp_info_heap_compact = { "heap_compact", 0x800A51E0u, "i", 'v', 32, pp_thunk_heap_compact, 'g' };
