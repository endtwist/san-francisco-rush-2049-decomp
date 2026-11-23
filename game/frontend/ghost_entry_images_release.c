/*
 * ghost_entry_images_release — releases the image of a profile object.
 *
 * If the object's image pointer (+36) is set, takes the lock 0x80152770, frees the image and clears the pointer and field +76 of the object's slot; then frees the object's pak note image (+4) when it has one.
 *
 * ROM: 0x800CBE8C (160 bytes)
 *
 * Native (round 5, U2-ghost-slots: the record is the ghost's pak entry): h is a PakEntrySlot of the pak entry pool and the object o its PakEntry (+4 the note handle,
 * +36 `samples`, the handle slot of the inflated samples, +40 `image`, the handle slot of the ghost block). The earlier version took h for a
 * PakNoteHandle and o for a PakNote (image / bound at +36 / +40: members that never belonged to a note). A handle is the N64 address of a slot of a heap
 * handle table (not mirrored: the registry heap calls take the address, heap_free finds the block); the file's private heap_find / heap_block_find /
 * heap_free / pak_note_image_free are static copies on the native heap. No session calls it.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_ghost.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_ghost_entry_images_release(PakEntrySlot *h);
void heap_poison_range(void *bytes, u32 size);   /* memory/heap_poison.c */

/* heap_find @ 0x80095F8C (this file's private copy): the last heap on the chain whose [first block, end) holds addr */
static Heap *heap_find_in(u32 addr)
{
    Heap *found = NULL;
    Heap *heap;

    for (heap = nat_heap_default(); heap != NULL; heap = heap->next)
        if (addr >= nat_obj_n64(heap->first) && addr < heap->end)
            found = heap;
    return found;
}

/* heap_block_find @ 0x80095EF4 (private copy): the block of `heap` with the given tag whose payload holds addr; an address inside a handle table's
 * slot array is a handle, the payload address is the word in the slot. The first table is the heap header's own, later tables are N64 words. */
static Block *block_find(Heap *heap, u32 addr, s32 tag)
{
    u32 count = (u32)heap->tbl_count;
    u32 slots = heap->tbl_slots ? nat_map_n64(heap->tbl_slots) : 0;
    u32 next = heap->tbl_next ? nat_map_n64(heap->tbl_next) : 0;
    Block *b;

    for (;;) {
        if (slots == 0)
            break;
        if (addr >= slots && addr < slots + count * 4u) {
            addr = nat_peek_u32(addr);
            break;
        }
        if (next == 0)
            break;
        count = nat_peek_u32(next);
        slots = nat_peek_u32(next + 4);
        next = nat_peek_u32(next + 8);
    }
    for (b = heap->first; b != NULL; b = b->next) {
        if (tag == b->tag && addr >= nat_obj_n64(b) && (b->next == NULL || addr < nat_obj_n64(b->next)))
            break;
    }
    return b;
}

/* heap_free @ 0x80095FD8 (private copy): free the block of the tag that holds `address` and merge it with free neighbours; the poison fill of the
 * freed bytes stays a call (heap_poison): the bytes of a freed payload are not state. */
static void heap_free_here(u32 address, s32 tag)
{
    Heap *heap = heap_find_in(address);
    Block *block = block_find(heap, address, tag);
    Block *next;
    Block *prev;

    heap_poison_range(nat_map_host(nat_obj_n64(block) + 32), block->size);
    if (block->owner != NULL)
        nat_poke_u32(nat_map_n64(block->owner), 0);
    next = block->next;
    if (next != NULL && !next->used) {
        block->next = next->next;
        if (block->next != NULL)
            block->next->prev = block;
        else
            heap->last = block;
        block->size += next->size + 32;
        {
            u32 header = nat_obj_n64(next);

            nat_obj_free(next);
            heap_poison_range(nat_map_host(header), 32);
        }
    }
    prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev != NULL && !prev->used) {
        prev->next = block->next;
        if (prev->next != NULL)
            prev->next->prev = prev;
        else
            heap->last = prev;
        prev->size += block->size + 32;
        {
            u32 header = nat_obj_n64(block);

            nat_obj_free(block);
            heap_poison_range(nat_map_host(header), 32);
        }
    }
}

/* the busy flag of a file entry of the pak's state */
static void pak_seat_busy_clear(u32 port, u32 file)
{
    NAT_AT(NAT_AT(paks, port).file_busy, file) = 0;
}

/* pak_note_image_free @ 0x800A25C0 (private copy): frees the image block held in word +72 of the note `h` names and clears the pak seat's busy flag */
static void note_image_free(PakNoteHandle *h)
{
    PakNote *s = h->note;

    if ((u32)s->enabled != 0) {
        u32 data = (u32)s->enabled;

        nat_heap_lock_take();
        heap_free_here(data, 0);
        nat_heap_lock_give();
        s->enabled = 0;
        pak_seat_busy_clear(s->port, s->file);
    }
}

void pp_ghost_entry_images_release(PakEntrySlot *h)
{
    PakEntry *o = ghost_entry(h);

    if (ghost_samples(o) != NULL) {
        u32 old = nat_map_n64(o->samples);

        nat_heap_lock_take();
        heap_free_here(old, 0);
        nat_heap_lock_give();
        o->samples = NULL;
        ghost_header(o)->offset = NULL;                   /* the sample pointer of the ghost block */
        if (o->note != NULL) {
            note_image_free(o->note);
            o->image = NULL;
        }
    }
}

PPRet pp_thunk_ghost_entry_images_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_ghost_entry_images_release(ghost_slot_arg(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_ghost_entry_images_release = { "ghost_entry_images_release", 0x800CBE8Cu, "i", 'v', 32, pp_thunk_ghost_entry_images_release, 'g' };
