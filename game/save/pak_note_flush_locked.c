/*
 * pak_note_flush_locked — pak_note_flush under the pak lock, with the port's busy and result bytes around it.
 *
 * h -> note n, port n->port. The pak lock queue (0x801497D0, created on first use) is taken, paks[port].busy = 1 and .result = 0, then
 * pak_note_flush(h, mode) runs; its result becomes paks[port].result, busy is cleared, the lock is released, and the function returns
 * the port's result byte (signed).
 *
 * Native: the handle is a PakNoteHandle, the port a PakState; the lock-queue calls stay registry calls (the message slot of osRecvMesg is
 * the cell of the unconverted frame, 0x58 bytes, word 0x4C); pak_note_flush is called through its registry macro with the handle's N64
 * address until the switch (it makes registry calls of its own, which a direct call would put into this function's replay log).
 * A port outside the four records is a fault (NAT_AT).
 *
 * ROM: 0x800A2378 (396 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef pak_note_flush_locked   /* rom_calls.h: the registry call macro of this function */
#undef pak_note_flush          /* the native function (game/save/pak_note_flush.c) is called directly */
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
