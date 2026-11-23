/*
 * nat_ghost.h -- the ghost pak entry records of the native functions of game/save and game/frontend (pak_block_verify, ghost_load_inflate,
 * ghost_slot_bind, ghost_entry_images_release, pak_ghost_compress).
 *
 * The ghost chain walks one record: a slot of pak_entry_slots (PakEntrySlot) whose word is an entry of the pak_entries pool (PakEntry). The entry's
 * `note` is the handle of the Controller Pak note the ghost came from, its `image` the heap handle slot (GhostHandle) whose word is the ghost
 * block (GhostHeader: the 88-byte header, the deflated stream behind it) and its `samples` the heap handle slot (GhostDataHandle) of the
 * inflated sample bytes the header's `offset` names.
 *
 * The handle slots and blocks are heap objects: a pointer member of a pool record that names one reaches the native code as the address
 * the image import made of it (a token, or the member of a global block the address falls in), so the accessors below make the object that
 * address names (nat_obj_at, as ghost_record_insert does for the handle it allocates; the object of that type already there is returned) before
 * it is walked. In the end state the pointers are the objects and the accessors are the dereferences.
 */
#ifndef NAT_GHOST_H
#define NAT_GHOST_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

/* The 88-byte header of a ghost block as the game stores it (big-endian members in N64 order): the file checksum, the copy of a header into a
 * block and the record insert read and write it as bytes; the members are the native header. */
enum { GHOST_HEADER_BYTES = 88 };

static inline void gh_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static inline u32 gh_get32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static inline void gh_putf(u8 *p, f32 f) { u32 w; memcpy(&w, &f, 4); gh_put32(p, w); }
static inline f32 gh_getf(const u8 *p) { u32 w = gh_get32(p); f32 f; memcpy(&f, &w, 4); return f; }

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
    raw[0x24] = (u8)((u16)g->cleared_36 >> 8); raw[0x25] = (u8)g->cleared_36;
    memcpy(raw + 0x26, g->cleared_pad, 2);
    gh_put32(raw + 0x28, (u32)g->ident_a); gh_put32(raw + 0x2C, (u32)g->ident_b);
    gh_put32(raw + 0x30, g->best_time); gh_putf(raw + 0x34, g->tick_len); gh_putf(raw + 0x38, g->score);
    gh_put32(raw + 0x3C, g->bytes); gh_put32(raw + 0x40, (u32)g->samples_bytes); gh_put32(raw + 0x44, g->stream_sum); gh_put32(raw + 0x48, g->samples_sum);
    gh_put32(raw + 0x4C, nat_map_n64(g->offset)); gh_put32(raw + 0x50, g->head); gh_put32(raw + 0x54, g->tail);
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
    g->cleared_36 = (s16)((u16)raw[0x24] << 8 | raw[0x25]);
    memcpy(g->cleared_pad, raw + 0x26, 2);
    g->ident_a = (s32)gh_get32(raw + 0x28); g->ident_b = (s32)gh_get32(raw + 0x2C);
    g->best_time = gh_get32(raw + 0x30); g->tick_len = gh_getf(raw + 0x34); g->score = gh_getf(raw + 0x38);
    g->bytes = gh_get32(raw + 0x3C); g->samples_bytes = (s32)gh_get32(raw + 0x40); g->stream_sum = gh_get32(raw + 0x44); g->samples_sum = gh_get32(raw + 0x48);
    g->offset = nat_map_host(gh_get32(raw + 0x4C)); g->head = gh_get32(raw + 0x50); g->tail = gh_get32(raw + 0x54);
}

/* the slot a registry argument names: a member of the pool, or the object made at that address */
static inline PakEntrySlot *ghost_slot_arg(u32 n64)
{
    PakEntrySlot *slot = (PakEntrySlot *)nat_map_host(n64);

    if (slot != NULL && nat_is_token(slot)) {
        slot = (PakEntrySlot *)nat_obj_at(NAT_SID_PakEntrySlot, n64);
    }
    return slot;
}

/* the entry of a slot; the original read through the slot's word, so a slot without an entry is a fault */
static inline PakEntry *ghost_entry(const PakEntrySlot *slot)
{
    if (slot == NULL || slot->entry == NULL) {
        pp_fault("ghost: pak entry slot without an entry", 0);
    }
    return slot->entry;
}

/* the handle slot of an entry's ghost block, or NULL */
static inline GhostHandle *ghost_image(PakEntry *entry)
{
    if (entry->image != NULL) {
        entry->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, nat_map_n64(entry->image));
    }
    return entry->image;
}

/* the handle slot of an entry's inflated samples, or NULL */
static inline GhostDataHandle *ghost_samples(PakEntry *entry)
{
    if (entry->samples != NULL) {
        entry->samples = (GhostDataHandle *)nat_obj_at(NAT_SID_GhostDataHandle, nat_map_n64(entry->samples));
    }
    return entry->samples;
}

/* the ghost block of an entry; a block that is not there (the original read through address 0) is a fault */
static inline GhostHeader *ghost_header(PakEntry *entry)
{
    GhostHandle *handle = ghost_image(entry);

    if (handle == NULL || handle->header == NULL) {
        pp_fault("ghost: pak entry without a ghost block", 0);
    }
    handle->header = (GhostHeader *)nat_obj_at(NAT_SID_GhostHeader, nat_map_n64(handle->header));
    return handle->header;
}
#endif
