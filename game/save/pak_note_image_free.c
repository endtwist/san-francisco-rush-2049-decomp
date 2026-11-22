/*
 * pak_note_image_free — frees a note's in-RAM image.
 *
 * h -> slot s. When the image pointer (s+72) is set, frees it under the
 * 0x80152770 lock, clears the pointer and clears byte +134 of the file's
 * entry in the port record (the flag pak_note_load sets for a partial
 * read). The file also holds private copies of the heap routines
 * heap_find, heap_block_find and heap_free used to do the free.
 *
 * ROM: 0x800A25C0 (176 bytes)  pak_note_image_free
 * ROM: 0x80095F8C  heap_find
 * ROM: 0x80095EF4  heap_block_find
 * ROM: 0x80095FD8  heap_free
 * Native: the handle is a PakNoteHandle, the slot a PakNote (its word +72 is the image: the N64 address of a heap payload, kept as the member
 * `enabled` of the model), the entry flag paks[port].file_busy[file]. The private heap copies run on the native Heap / Block objects
 * (nat_heap.h), as heap_free does; the poison fill of the freed bytes stays a call (heap_poison), as the lock queue operations do. A port outside
 * the four records, a file outside the 16 entries, or an image address no heap holds is a fault (NAT_AT / NULL heap).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_heap.h"
#include "rom_calls.h"

void pp_pak_note_image_free(PakNoteHandle *h);

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds addr */
static Heap *note_heap_find(u32 addr)
{
    Heap *found = NULL;
    Heap *heap;

    for (heap = nat_heap_default(); heap != NULL; heap = heap->next) {
        if (addr >= nat_obj_n64(heap->first) && addr < heap->end) {
            found = heap;
        }
    }
    return found;
}

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds addr. The first handle table is the heap
 * header's own (count, slots); later tables are read as N64 words (count, slots, next). An addr inside a table's slot array is a handle:
 * the payload address is the word in the slot. */
static Block *note_block_find(Heap *heap, u32 addr, s32 tag)
{
    u32 count = (u32)heap->tbl_count;
    u32 slots = heap->tbl_slots ? nat_map_n64(heap->tbl_slots) : 0;
    u32 next = heap->tbl_next ? nat_map_n64(heap->tbl_next) : 0;
    Block *block;

    for (;;) {
        if (slots == 0) {
            break;
        }
        if (addr >= slots && addr < slots + count * 4u) {
            addr = nat_peek_u32(addr);
            break;
        }
        if (next == 0) {
            break;
        }
        count = nat_peek_u32(next);
        slots = nat_peek_u32(next + 4);
        next = nat_peek_u32(next + 8);
    }
    for (block = heap->first; block != NULL; block = block->next) {
        if (tag == block->tag && addr >= nat_obj_n64(block) && (block->next == NULL || addr < nat_obj_n64(block->next))) {
            break;
        }
    }
    return block;
}

/* heap_free @ 0x80095FD8: free the block of the tag that holds `address` and merge it with free neighbours */
static void note_heap_free(u32 address, s32 tag)
{
    Heap *heap = note_heap_find(address);
    Block *block;
    Block *next;
    Block *prev;

    if (heap == NULL) {
        pp_fault("pak note image outside every heap", address);
    }
    block = note_block_find(heap, address, tag);
    if (block == NULL) {
        pp_fault("pak note image has no block", address);
    }
    heap_poison(nat_obj_n64(block) + 32, block->size);
    if (block->owner != NULL) {
        nat_poke_u32(nat_map_n64(block->owner), 0);     /* the handle slot that held the payload address */
    }
    next = block->next;
    if (next != NULL && !next->used) {
        block->next = next->next;
        if (block->next != NULL) {
            block->next->prev = block;
        } else {
            heap->last = block;
        }
        block->size += next->size + 32;
        {
            u32 header = nat_obj_n64(next);

            nat_obj_free(next);
            heap_poison(header, 32);
        }
    }
    prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev != NULL && !prev->used) {
        prev->next = block->next;
        if (prev->next != NULL) {
            prev->next->prev = prev;
        } else {
            heap->last = prev;
        }
        prev->size += block->size + 32;
        {
            u32 header = nat_obj_n64(block);

            nat_obj_free(block);
            heap_poison(header, 32);
        }
    }
}

void pp_pak_note_image_free(PakNoteHandle *h)
{
    PakNote *s = h->note;

    if (s->enabled != 0) {
        u32 data = (u32)s->enabled;

        osRecvMesg(nat_heap_lock(), NULL, OS_MESG_BLOCK);
        note_heap_free(data, 0);
        osSendMesg(nat_heap_lock(), NULL, OS_MESG_NOBLOCK);
        s->enabled = 0;
        NAT_AT(NAT_AT(paks, s->port).file_busy, s->file) = 0;
    }
}

PPRet pp_thunk_pak_note_image_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_image_free((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_image_free = { "pak_note_image_free", 0x800A25C0u, "i", 'v', 32, pp_thunk_pak_note_image_free, 'g' };
