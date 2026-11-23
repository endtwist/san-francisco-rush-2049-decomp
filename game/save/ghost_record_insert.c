/*
 * ghost_record_insert — inserts a ghost record into the ghost table.
 *
 * `entry` is an 88-byte ghost header and `payload` the ghost data that
 * follows it (header.bytes long). The row of the table at the ghost state's
 * slot_table is chosen from the header's player and mode (a single row when the s8
 * unk_80156994 is 0). The row has u8 unk_8013FECA slots of 44-byte records.
 * Scanning from slot 0, it finds the first slot holding a record of the same
 * player and mode whose score is not above the entry's; the entry goes into
 * the slot before it, and nothing is stored if that is before slot 0.
 * Slot 0's record is released, the records of slots 1 up to the insertion
 * slot move down one slot, and the new record gets the player, mode,
 * 13-byte name, 8-byte ident and score, plus a heap block holding the header
 * and payload with its offset, head and tail fields zeroed.
 * The static helper release_handle frees a heap block under the lock
 * message queue at 0x80152770; it has no ROM address of its own.
 *
 * ROM: 0x800CB748 (600 bytes)
 * Native: the table is slot_table->recs[] (row * 3 + slot, 40 pointers to GhostRecord), a record's handle is a GhostHandle whose header is the
 * GhostHeader of the block; the heap handle table is not modelled, so the handle slot heap_handle_alloc returns is made an object
 * (nat_obj_at) where the record takes it. `entry` and `payload` are windows of the ghost file bytes (native/nat_buf.h, big-endian on-disk
 * format; the thunk builds them) and the callees that copy them (memmove, memcpy, heap_free, heap_handle_alloc) still take N64 addresses:
 * the copy of the payload goes to the address after the 88-byte header of the block (the payload has no members). A slot index outside the 40
 * records, or a record without a block where the scan reads one, is a fault (NAT_AT / header_of); the original read low memory.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
void heap_free(u32 address, s32 tag);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);

void pp_ghost_record_insert(const u8 *entry, const u8 *payload);
static void pp_release_handle(GhostHandle *handle);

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
static GhostRecord *record_at(s32 index)
{
    GhostRecord *record = NAT_AT(ghost_8012E6F8.slot_table->recs, index);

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
    GhostRecord *record;
    GhostHeader *block;
    u32 handle_addr;

    if (unk_80156994 == 0) {
        first = 0;
    } else {
        first = ((mode ? 6 : 0) + player) * 3;
    }
    for (i = 0; i < (u8)unk_8013FECA; i++) {
        GhostHandle *h = record_at(first + i)->handle;

        if (h != NULL && player == header_of(h)->player && mode == header_of(h)->mode && !(score < header_of(h)->score)) {
            break;
        }
    }
    i--;
    if (i < 0) {
        return;
    }
    if (record_at(first)->handle != NULL) {
        pp_release_handle(record_at(first)->handle);
    }
    for (j = 0; j < i; j++) {
        *record_at(first + j) = *record_at(first + j + 1);   /* the records below slot `i` move down one place */
    }
    record = record_at(first + i);
    record->player = player;
    record->mode = mode;
    memcpy(record->name, entry + 22, sizeof record->name);
    memcpy(record->ident, entry + 40, sizeof record->ident);
    record->score = score;
    handle_addr = (u32)pp_heap_handle_alloc(NULL, (s32)(bytes + 88u));
    record->handle = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, handle_addr);
    block = header_of(record->handle);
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

PPRet pp_thunk_ghost_record_insert(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin we, wp;
    const u8 *entry = nat_win_open(&we, a[0].v.i, 88);
    u32 bytes = be32(entry + 60);
    const u8 *payload = nat_win_open(&wp, a[1].v.i, bytes > 0x10000u ? 0x10000u : (bytes ? bytes : 4u));

    u32 table = nat_peek_u32(0x8012E6F8u);

    /* the harness state keeps the table pointer (a root member) as a plain word: make the table an object, its records follow */
    if (table) {
        ghost_8012E6F8.slot_table = (GhostSlotTable *)nat_obj_at(NAT_SID_GhostSlotTable, table);
    }
    nat_win_map(&we);
    nat_win_map(&wp);
    pp_ghost_record_insert(entry, payload);
    nat_win_unmap(&wp);
    nat_win_unmap(&we);
    nat_win_close(&wp);
    nat_win_close(&we);
    return r;
}
const PPPortInfo pp_info_ghost_record_insert = { "ghost_record_insert", 0x800CB748u, "ii", 'v', 32, pp_thunk_ghost_record_insert, 'g' };

static
void pp_release_handle(GhostHandle *handle)
{
    nat_heap_lock_take();
    heap_free(nat_map_n64(handle), 0);
    nat_heap_lock_give();
}
