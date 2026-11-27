/*
 * ghost_record_insert — inserts a ghost record into the ghost table.
 *
 * `entry` is the 88-byte ghost header read from a ghost file (big-endian) and `payload` the ghost data that follows it
 * (header.bytes long). The row of the slot table is chosen from the header's player and mode (a single row without the expansion
 * pak); a row has ghost_group_size slots of ghost records. Scanning from slot 0, it finds the first slot holding a record of the
 * same player and mode whose score is not above the entry's; the entry goes into the slot before it, and nothing is stored when
 * that is before slot 0. Slot 0's record is released, the records of slots 1 up to the insertion slot move down one slot, and the
 * new record gets the player, mode, name, ident and score plus a heap block holding the header and payload, with its offset, head
 * and tail fields zeroed. A slot outside the table, or a record without a block where the scan reads one, is a fault.
 *
 * ROM: 0x800CB748 (600 bytes)
 */
#include "native/nat_host.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "native/nat_ghost.h"
void heap_free(void *payload, s32 tag);
HandleSlot *heap_handle_alloc(Heap *heap, u32 size);

void pp_ghost_record_insert(const u8 *entry, const u8 *payload);

/* frees a ghost block under the heap lock */
static void pp_release_handle(GhostHandle *handle)
{
    nat_heap_lock_take();
    heap_free(handle, 0);
    nat_heap_lock_give();
}

/* the file's header fields, as the game reads them (big-endian) */
static inline u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* the header block of a record's handle (the original read its first word and then the header: a missing one is a fault) */
static GhostHeader *header_of(GhostHandle *handle)
{
    if (handle == NULL || handle->header == NULL) {
        pp_fault("ghost record without a block", 0);
    }
    return handle->header;
}

/* the record of slot `index` of the table (the original dereferenced the pointer: a missing record is a fault) */
static PakEntry *record_at(s32 index)
{
    PakEntry *record = NAT_AT(ghost_slots.slot_table->recs, index).entry;

    if (record == NULL) {
        pp_fault("ghost slot without a record", 0);
    }
    return record;
}

void pp_ghost_record_insert(const u8 *entry, const u8 *payload)
{
    s8 player = (s8)entry[6];
    u8 mode = entry[7];
    f32 score = nat_bits_f32(be32(entry + 56));
    u32 bytes = be32(entry + 60);
    s32 i;
    s32 j;
    s32 first;
    PakEntry *record;
    GhostHeader *block;
    HandleSlot *handle;

    if (expansion_pak == 0) {
        first = 0;
    } else {
        first = ((mode ? 6 : 0) + player) * 3;
    }
    for (i = 0; i < (u8)ghost_group_size; i++) {
        GhostHandle *h = record_at(first + i)->image;

        if (h != NULL && player == header_of(h)->player && mode == header_of(h)->mode && !(score < header_of(h)->score)) {
            break;
        }
    }
    i--;
    if (i < 0) {
        return;
    }
    if (record_at(first)->image != NULL) {
        pp_release_handle(record_at(first)->image);
    }
    for (j = 0; j < i; j++) {
        *record_at(first + j) = *record_at(first + j + 1);   /* the records below slot `i` move down one place */
    }
    record = record_at(first + i);
    record->track = player;
    record->hhigh = mode;
    memcpy(record->name, entry + 22, sizeof record->name);
    record->ident_a = (s32)be32(entry + 40);
    record->ident_b = (s32)be32(entry + 44);
    record->score = score;
    handle = heap_handle_alloc(NULL, bytes + 88u);
    record->image = (GhostHandle *)handle;
    block = (GhostHeader *)nat_heap_handle_record(handle, NAT_SID_GhostHeader);   /* the new block's header (every member is written below) */
    ghost_header_decode(block, entry);
    {
        NatWin window;
        u8 *stream = nat_win_open(&window, nat_map_n64(block) + GHOST_HEADER_BYTES, bytes);   /* the stream behind the header: a heap payload */

        memcpy(stream, payload, bytes);
        nat_win_close(&window);
    }
    block->offset = 0;
    block->tail = 0;
    block->head = block->tail;
}

