/*
 * heap_block_resize — resizes an allocated heap block in place.
 *
 * The argument is the payload pointer. Takes the heap lock (0x80152770), rounds the wanted size up to 32 bytes, finds the heap and block that hold the address and, when the block is large enough, splits off the surplus
 * (when it is at least 64 bytes) as a new free block; otherwise it grows into a free neighbouring block when there is room.
 *
 * ROM: 0x800CBBD4 (564 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void pp_heap_block_resize(void *payload, u32 desired);

/* The header of a free block that starts after `block`'s payload shrinks to `payload` bytes (or absorbs the free neighbour):
 * it is made at block + 32 + payload, in front of the bytes the block gives up. */
static Block *block_carve(Block *block, u32 payload)
{
    return nat_obj_new(NAT_SID_Block, nat_obj_n64(block) + 32 + payload);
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
                nat_obj_free(next);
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
            nat_obj_free(next);
            block->next = after;
            if (block->next != NULL)
                block->next->prev = block;
            else
                heap->last = block;
            desired = block->size + nsize + 32;
        } else {
            nat_obj_free(next);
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
    nat_heap_lock_give();
}

PPRet pp_thunk_heap_block_resize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_resize(nat_map_host(a[0].v.i), a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_resize = { "heap_block_resize", 0x800CBBD4u, "ii", 'v', 32, pp_thunk_heap_block_resize, 'g' };
