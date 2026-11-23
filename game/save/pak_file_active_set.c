/*
 * pak_file_active_set — marks a note's file entry active or inactive.
 *
 * `handle` is a pak note handle (port and file index). If the file entry's active byte differs from `active` it is updated.
 * Activating sets the port's files_active flag. Deactivating scans the 16 file entries and, when none is left active, clears
 * files_active and, unless file_table_valid is set, the port's enabled byte. A null handle does nothing. A port outside the four
 * records or a file outside the 16 entries is a fault.
 *
 * ROM: 0x800A3424 (228 bytes)
 */
#include "native/types.h"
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
