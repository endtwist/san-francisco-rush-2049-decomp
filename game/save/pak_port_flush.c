/*
 * pak_port_flush — writes back every modified note of a port.
 *
 * Clears the port's result byte (record +8) and returns 1 at once if the
 * modified byte (+11) is clear. Otherwise, under the pak lock with the
 * busy byte (+7) set, calls pak_note_flush(node, mode) for each handle on
 * the port's list whose note has an image and a modified file entry,
 * stopping at the first failure; each success sets the result byte.
 * Returns 1 when the whole list was processed, 0 if a flush failed.
 *
 * Native: the port is a PakState (result, active = the modified byte, busy, file_on), the list pak_note_lists[index] of PakNoteHandle with
 * the next handle in the note; the lock-queue calls stay registry calls (message slot: cell of the unconverted frame, 8 bytes, word 0);
 * pak_note_flush is called through its registry macro with the handle's N64 address until the switch (it makes registry calls of its own,
 * which a direct call would put into this function's replay log). A port outside the four records or a file index outside the 16 entries is a
 * fault (NAT_AT).
 *
 * ROM: 0x800A21A4 (468 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef pak_note_flush          /* the native function (game/save/pak_note_flush.c) is called directly */
s32 pak_note_flush(PakNoteHandle *h, s32 mode);

s32 pp_pak_port_flush(s32 index, s32 mode);

s32 pp_pak_port_flush(s32 index, s32 mode)
{
    PakState *port = &NAT_AT(paks, index);
    PakNoteHandle *node;

    port->result = 0;
    if (!port->active) {
        return 1;
    }
    if (!siq_created) {
        siq_created = 1;
        nat_si_queue_create();
    }
    nat_si_lock_take();
    port->busy = 1;
    node = pak_note_lists[index].head;
    while (node != NULL) {
        PakNote *file = node->note;
        PakNoteHandle *next = file->next;

        if (file->enabled != 0 && NAT_AT(port->file_on, file->file) != 0) {
            if (!pak_note_flush(node, mode)) {
                break;
            }
            port->result = 1;
        }
        node = next;
    }
    port->busy = 0;
    nat_si_lock_give();
    return node == NULL;
}

PPRet pp_thunk_pak_port_flush(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pak_port_flush((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_port_flush = { "pak_port_flush", 0x800A21A4u, "ii", 'i', 32, pp_thunk_pak_port_flush, 'g' };
