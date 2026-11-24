/*
 * ghost_slot_bind_back_select — binds a ghost slot for a handle.
 *
 * Returns ghost_slot_bind(h, 1, 1).
 *
 * ROM: 0x800CC804 (68 bytes)
 *
 * Native: h is the PakEntrySlot of the ghost's pak entry.
 */
#include "native/nat_ghost.h"

s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select);

s32 pp_ghost_slot_bind_back_select(PakEntrySlot *h)
{
    return pp_ghost_slot_bind(h, 1, 1);
}
