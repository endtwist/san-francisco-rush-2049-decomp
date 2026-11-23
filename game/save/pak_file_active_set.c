/*
 * pak_file_active_set — marks a note's file entry active or inactive.
 *
 * handle -> object gives the port (+16) and file index (+17). If the
 * file entry's active byte (record +132 + file * 40) differs from
 * `active` it is updated. Activating sets the port's files-active byte
 * (+10). Deactivating scans the 16 file entries and, when none is left
 * active, clears files-active and, unless the retained byte (+9) is set,
 * the port's enabled byte (+1). A zero handle does nothing.
 *
 * Native: the handle is a PakNoteHandle -> PakNote (port, file), the entry bytes are paks[port].file_active[file] and the port's
 * members files_active, retained_9 and enabled; a port outside the four records or a file outside the 16 entries is a fault (NAT_AT).
 *
 * ROM: 0x800A3424 (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void pp_pak_file_active_set(PakNoteHandle *handle, s32 active);

void pp_pak_file_active_set(PakNoteHandle *handle, s32 active)
{
    PakNote *note;
    PakState *port;
    s32 i;

    if (handle == NULL) {
        return;
    }
    note = handle->note;
    port = &NAT_AT(paks, note->port);
    if (active != NAT_AT(port->file_active, note->file)) {
        NAT_AT(port->file_active, note->file) = (s8)active;
        if (active) {
            port->files_active = 1;
        } else {
            for (i = 0; i < 16; i++) {
                if (port->file_active[i]) {
                    break;
                }
            }
            if (i >= 16) {
                port->files_active = 0;
                if (port->file_table_valid == 0) {
                    port->enabled = 0;
                }
            }
        }
    }
}

PPRet pp_thunk_pak_file_active_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_file_active_set(a[0].v.i ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i) : NULL, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_file_active_set = { "pak_file_active_set", 0x800A3424u, "ii", 'v', 32, pp_thunk_pak_file_active_set, 'g' };
