/*
 * heap_block_resize — resizes an allocated heap block in place.
 *
 * The argument is the payload pointer. Takes the heap lock, rounds the wanted size up to 32 bytes, finds the heap and block that hold the address and, when the block is
 * large enough, splits off the surplus (when it is at least 64 bytes) as a new free block; otherwise it grows into a free neighbouring block when there is room.
 *
 * ROM: 0x800CBBD4 (564 bytes)
 */
#include "native/nat_host.h"

/* The header of a free block that starts after `block`'s payload shrinks to `payload` bytes (or absorbs the free neighbour):
 * it is made at block + 32 + payload, in front of the bytes the block gives up. */
static Block *block_carve(Block *block, u32 payload)
{
    return nat_heap_block_new(block->heap, block->pos + 32 + payload, NULL, NULL, 0, 0, NULL, 0);
}

static void block_make_free(Block *b, Block *next, Block *prev, u32 size)
{
    b->next = next;
    b->prev = prev;
    b->size = size;
    b->owner = NULL;
    b->used = 0;
    b->tag = 0;
    b->lock = 0;
    b->magic = NAT_HEAP_MAGIC;
}

void pp_heap_block_resize(void *payload, u32 desired)
{
    Heap *heap;
    Block *block;
    Block *next;
    Block *moved;
    u32 size;

    nat_heap_lock_take();
    desired = (desired + 31) & ~31u;
    heap = nat_heap_find(payload);
    block = nat_heap_block_find(heap, payload, 0);
    size = block->size;
    if (size >= desired) {
        next = block->next;
        if (next == NULL || next->used != 0) {
            /* no free neighbour: the surplus (at least 64 bytes) becomes a free block of its own */
            if (size - desired >= 64) {
                nat_heap_payload_release((u8 *)nat_heap_block_payload(block) + desired, size - desired);   /* the bytes the block gives up hold no records any more */
                moved = block_carve(block, desired);
                block_make_free(moved, block->next, block, block->size - desired - 32);
                if (moved->next != NULL)
                    moved->next->prev = moved;
                else
                    heap->last = moved;
                block->next = moved;
                block->size = desired;
            }
        } else {
            /* the surplus (at least 32 bytes) joins the free neighbour, whose header moves up */
            if (size - desired >= 32) {
                u32 nsize = next->size;
                Block *after = next->next;
                nat_heap_block_drop(next);
                nat_heap_payload_release((u8 *)nat_heap_block_payload(block) + desired, size - desired);
                moved = block_carve(block, desired);
                block_make_free(moved, after, block, block->size - desired + nsize);
                if (moved->next != NULL)
                    moved->next->prev = moved;
                else
                    heap->last = moved;
                block->next = moved;
                block->size = desired;
            }
        }
    } else {
        /* grow into the free neighbour behind the block */
        u32 nsize;
        Block *after;

        next = block->next;
        nsize = next->size;
        after = next->next;
        if (nsize - desired + size < 32) {
            /* the neighbour is used up whole */
            nat_heap_block_drop(next);
            block->next = after;
            if (block->next != NULL)
                block->next->prev = block;
            else
                heap->last = block;
            desired = block->size + nsize + 32;
        } else {
            nat_heap_block_drop(next);
            moved = block_carve(block, desired);
            block_make_free(moved, after, block, block->size + nsize - desired);
            if (moved->next != NULL)
                moved->next->prev = moved;
            else
                heap->last = moved;
            block->next = moved;
        }
        block->size = desired;
    }
    nat_heap_sync(heap);
    nat_heap_lock_give();
}
