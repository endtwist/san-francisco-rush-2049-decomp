/*
 * heap_compact — reclaims unreferenced blocks and packs movable blocks down.
 *
 * Under the heap lock it makes two passes over a heap (NULL selects the default heap). Pass 1
 * frees every used block that has no owner slot, no lock count and tag 0 (so a plain heap_alloc
 * block survives only while it is locked or tagged). Pass 2 takes each used, unlocked block that
 * has an owner slot, looks for a free block earlier in the heap that is big enough (or directly
 * in front of it), moves the payload there with memmove, writes the new payload address through
 * the owner slot, splits off a remainder of 64 bytes or more as a free block, and frees the old
 * block. A header that heap_free merged away has its magic overwritten, which is how `after` is
 * tested for survival.
 *
 * ROM: 0x800A51E0 (680 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
void heap_free(void *payload, s32 tag);

void pp_heap_compact(Heap *hint);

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
                cursor->used = 1;
                cursor->tag = block->tag;
                cursor->lock = block->lock;
                size = block->size;
                block->owner = NULL;
                nat_heap_payload_move(nat_heap_block_payload(cursor), nat_heap_block_payload(block), block->size);
                ((HandleSlot *)cursor->owner)->payload = nat_heap_block_payload(cursor);   /* the handle slot names the moved payload (the original wrote the
                                                                                                slot first: the moved bytes hold no record, so the slot is set after) */
                if (adjacent || cursor->size - size >= 64) {
                    tail = nat_heap_block_new(heap, cursor->pos + size + 32, adjacent ? after : cursor->next, cursor, 0, 0, NULL, 0);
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
                    if (adjacent) {
                        nat_heap_block_drop(block);   /* its header bytes are moved payload bytes now */
                        block = tail;
                    }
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
    nat_heap_sync(heap);
    nat_heap_lock_give();
}
