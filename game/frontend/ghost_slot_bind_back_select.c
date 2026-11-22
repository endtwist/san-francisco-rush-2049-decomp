/*
 * ghost_slot_bind_back_select — binds a ghost slot for a handle.
 *
 * Returns ghost_slot_bind(h, 1, 1).
 *
 * ROM: 0x800CC804 (68 bytes)
 *
 * Native: h is the PakEntrySlot of the ghost's pak entry; ghost_slot_bind stays a registry call on its N64 address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select);

s32 pp_ghost_slot_bind_back_select(PakEntrySlot *h);

s32 pp_ghost_slot_bind_back_select(PakEntrySlot *h)
{
    return pp_ghost_slot_bind(h, 1, 1);
}

PPRet pp_thunk_ghost_slot_bind_back_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_ghost_slot_bind_back_select(ghost_slot_arg(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_ghost_slot_bind_back_select = { "ghost_slot_bind_back_select", 0x800CC804u, "i", 'i', 32, pp_thunk_ghost_slot_bind_back_select, 'g' };
