/*
 * pak_note_flush_locked — pak_note_flush under the pak lock, with the port's busy and result bytes around it.
 *
 * `h` is a pak note handle. The pak lock is taken (its queue is created on first use), the port's busy flag is set and result
 * cleared, then pak_note_flush(h, mode) runs; its result becomes the port's result byte, busy is cleared, the lock is released, and
 * the function returns the port's result (signed). A port outside the four records is a fault.
 *
 * ROM: 0x800A2378 (396 bytes)
 */
#include "native/nat_host.h"
#include "native/nat_bounds.h"
s32 pak_note_flush(PakNoteHandle *h, s32 mode);

s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode);

s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode)
{
    PakState *pk = &NAT_AT(paks, h->note->port);
    s32 v;

    if (siq_created == 0) {
        siq_created = 1;
        nat_si_queue_create();
    }
    nat_si_lock_take();
    pk->busy = 1;
    pk->result = 0;
    v = pak_note_flush(h, mode);
    pk->result = (s8)v;
    pk->busy = 0;
    nat_si_lock_give();
    return pk->result;
}

PPRet pp_thunk_pak_note_flush_locked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pak_note_flush_locked((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_flush_locked = { "pak_note_flush_locked", 0x800A2378u, "ii", 'i', 32, pp_thunk_pak_note_flush_locked, 'h' };
