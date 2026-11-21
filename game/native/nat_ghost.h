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
 * token the image import made of it, so the three accessors below make the object the token names (nat_obj_at, as ghost_record_insert does for
 * the handle it allocates) before it is walked. In the end state the pointers are the objects and the accessors are the dereferences.
 */
#ifndef NAT_GHOST_H
#define NAT_GHOST_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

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
    if (entry->image != NULL && nat_is_token(entry->image)) {
        entry->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, nat_map_n64(entry->image));
    }
    return entry->image;
}

/* the handle slot of an entry's inflated samples, or NULL */
static inline GhostDataHandle *ghost_samples(PakEntry *entry)
{
    if (entry->samples != NULL && nat_is_token(entry->samples)) {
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
    if (nat_is_token(handle->header)) {
        handle->header = (GhostHeader *)nat_obj_at(NAT_SID_GhostHeader, nat_map_n64(handle->header));
    }
    return handle->header;
}
#endif
