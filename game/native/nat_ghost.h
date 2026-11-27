/*
 * nat_ghost.h -- the ghost pak entry records of the native functions of game/save and game/frontend (pak_block_verify, ghost_load_inflate,
 * ghost_slot_bind, ghost_entry_images_release, pak_ghost_compress).
 *
 * The ghost chain walks one record: a slot of pak_entry_slots (PakEntrySlot) whose word is an entry of the pak_entries pool (PakEntry). The entry's
 * `note` is the handle of the Controller Pak note the ghost came from, its `image` the heap handle slot (GhostHandle) whose word is the ghost
 * block (GhostHeader: the 88-byte header, the deflated stream behind it) and its `samples` the heap handle slot (GhostDataHandle) of the
 * inflated sample bytes the header's `offset` names.
 *
 * The handles are slots of the heap's handle tables (nat_heap.h): `image` and `samples` point at them, and the ghost block is the payload of `image`
 * read as a GhostHeader record (nat_heap_handle_record makes it from the bytes when the slot does not name one: after the pak read of the note or a
 * move of the block).
 */
#ifndef NAT_GHOST_H
#define NAT_GHOST_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"

/* The 88-byte header of a ghost block as the game stores it (big-endian members in N64 order): the file checksum, the copy of a header into a
 * block and the record insert read and write it as bytes; the members are the native header. */
enum { GHOST_HEADER_BYTES = 88 };

/* the deflated stream behind the header: the bytes from +88 to the end of the ghost block's heap block, in place (nat_res_typed.c) */
u8 *ghost_stream(GhostHeader *block);

static inline void gh_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static inline u32 gh_get32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static inline void gh_putf(u8 *p, f32 f) { u32 w; memcpy(&w, &f, 4); gh_put32(p, w); }
static inline f32 gh_getf(const u8 *p) { u32 w = gh_get32(p); f32 f; memcpy(&f, &w, 4); return f; }

/* The sample buffer a saved header's offset word names: the word is the original's address of a heap payload (0: none; the save code clears it before
 * a header is written, so a saved header holds 0); a word that lies in no heap names no bytes the game has (a fault). */
static inline void *ghost_saved_samples_place(u32 word)
{
    const Heap *h;
    unsigned i;

    if (word == 0)
        return NULL;
    for (i = 0; (h = nat_heap_nth(i)) != NULL; i++)
        if (word >= h->origin && word - h->origin < nat_heap_end_pos(h))
            return nat_heap_place((Heap *)h, word - h->origin);
    pp_fault("ghost header: the sample offset names no heap place", word);
    return NULL;
}
static inline void ghost_header_encode(const GhostHeader *g, u8 raw[GHOST_HEADER_BYTES])
{
    memset(raw, 0, GHOST_HEADER_BYTES);
    gh_put32(raw + 0x00, g->checksum);
    raw[0x04] = g->format; raw[0x05] = (u8)g->loaded; raw[0x06] = (u8)g->player; raw[0x07] = g->mode; raw[0x08] = g->car;
    memcpy(raw + 0x09, g->setup_front, 3);
    raw[0x0C] = (u8)g->tire;
    memcpy(raw + 0x0D, g->setup_mid, 2);
    raw[0x0F] = g->paint_r; raw[0x10] = g->paint_g; raw[0x11] = (u8)g->paint_b; raw[0x12] = (u8)g->tyre; raw[0x13] = g->setup_gap;
    raw[0x14] = (u8)g->wheel_front; raw[0x15] = (u8)g->wheel_rear;
    memcpy(raw + 0x16, g->name, 13);
    raw[0x23] = g->name_pad;
    raw[0x24] = (u8)((u16)g->cleared >> 8); raw[0x25] = (u8)g->cleared;
    memcpy(raw + 0x26, g->cleared_pad, 2);
    gh_put32(raw + 0x28, (u32)g->ident_a); gh_put32(raw + 0x2C, (u32)g->ident_b);
    gh_put32(raw + 0x30, g->best_time); gh_putf(raw + 0x34, g->tick_len); gh_putf(raw + 0x38, g->score);
    gh_put32(raw + 0x3C, g->bytes); gh_put32(raw + 0x40, (u32)g->samples_bytes); gh_put32(raw + 0x44, g->stream_sum); gh_put32(raw + 0x48, g->samples_sum);
    gh_put32(raw + 0x4C, g->offset != NULL ? heap_payload_origin(g->offset) : 0);   /* the sample buffer's address in the original (a heap payload) */ gh_put32(raw + 0x50, g->head); gh_put32(raw + 0x54, g->tail);
}

static inline void ghost_header_decode(GhostHeader *g, const u8 raw[GHOST_HEADER_BYTES])
{
    g->checksum = gh_get32(raw + 0x00);
    g->format = raw[0x04]; g->loaded = (s8)raw[0x05]; g->player = (s8)raw[0x06]; g->mode = raw[0x07]; g->car = raw[0x08];
    memcpy(g->setup_front, raw + 0x09, 3);
    g->tire = (s8)raw[0x0C];
    memcpy(g->setup_mid, raw + 0x0D, 2);
    g->paint_r = raw[0x0F]; g->paint_g = raw[0x10]; g->paint_b = (s8)raw[0x11]; g->tyre = (s8)raw[0x12]; g->setup_gap = raw[0x13];
    g->wheel_front = (s8)raw[0x14]; g->wheel_rear = (s8)raw[0x15];
    memcpy(g->name, raw + 0x16, 13);
    g->name_pad = raw[0x23];
    g->cleared = (s16)((u16)raw[0x24] << 8 | raw[0x25]);
    memcpy(g->cleared_pad, raw + 0x26, 2);
    g->ident_a = (s32)gh_get32(raw + 0x28); g->ident_b = (s32)gh_get32(raw + 0x2C);
    g->best_time = gh_get32(raw + 0x30); g->tick_len = gh_getf(raw + 0x34); g->score = gh_getf(raw + 0x38);
    g->bytes = gh_get32(raw + 0x3C); g->samples_bytes = (s32)gh_get32(raw + 0x40); g->stream_sum = gh_get32(raw + 0x44); g->samples_sum = gh_get32(raw + 0x48);
    g->offset = ghost_saved_samples_place(gh_get32(raw + 0x4C)); g->head = gh_get32(raw + 0x50); g->tail = gh_get32(raw + 0x54);
}

/* the entry of a slot; the original read through the slot's word, so a slot without an entry is a fault */
static inline PakEntry *ghost_entry(const PakEntrySlot *slot)
{
    if (slot == NULL || slot->entry == NULL) {
        pp_fault("ghost: pak entry slot without an entry", 0);
    }
    return slot->entry;
}

/* the handle of an entry's ghost block, or NULL */
static inline GhostHandle *ghost_image(PakEntry *entry)
{
    return entry->image;
}

/* the handle of an entry's inflated samples, or NULL */
static inline GhostDataHandle *ghost_samples(PakEntry *entry)
{
    return entry->samples;
}

/* the ghost block of an entry (the handle's payload read as the 88-byte header); a block that is not there (the original read through address 0) is a fault */
static inline GhostHeader *ghost_header(PakEntry *entry)
{
    GhostHandle *handle = ghost_image(entry);

    if (handle == NULL || handle->header == NULL) {
        pp_fault("ghost: pak entry without a ghost block", 0);
    }
    /* the race's demo ghosts (race_load: ghost_race_header_cells) name a header of ghost_race_headers itself, no heap block */
    if (handle->header >= &ghost_race_headers[0] && handle->header < &ghost_race_headers[sizeof ghost_race_headers / sizeof ghost_race_headers[0]])
        return handle->header;
    return (GhostHeader *)nat_heap_handle_record((HandleSlot *)handle, NAT_SID_GhostHeader);
}

/* Slot `index` of the ghost slot table at any index. The table's record holds the 40 slots of the race venues; for an arena venue the car select
 * computes the place of its three slots past the table's heap block (and an index below 0 lies before it). No slot of the table lies there: the
 * place is the heap's byte `index` words from the table (nat_heap_place_at: its original address is the one the original keeps), compared and
 * never read. */
static inline PakEntrySlot *ghost_slot_table_at(GhostSlotTable *table, s32 index)
{
    if (index >= 0 && index < (s32)(sizeof table->recs / sizeof table->recs[0]))
        return &table->recs[index];
    return (PakEntrySlot *)nat_heap_place_at(table, index * 4);
}
#endif
