/*
 * pak_port_dirty_refresh — clears a port's modified flag when no note is modified.
 *
 * If the port's active (modified) flag is set, walks the port's note list and stops at the first note that has an image and whose
 * file entry is marked modified (file_on). If no such note exists, clears the flag. A port or file index out of range is a fault.
 *
 * ROM: 0x800A1BB4 (184 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void pp_pak_port_dirty_refresh(s32 index)
{
    PakState *port = &ARRAY_AT(paks, index);
    PakNoteHandle *p;
    PakNote *data;
    PakNoteHandle *next;

    if (port->active != 0) {
        p = ARRAY_AT(pak_note_lists, index).head;
        while (p != NULL) {
            data = p->note;
            next = data->next;
            if (data->image_handle != NULL) {
                if (ARRAY_AT(port->file_on, data->file) != 0) {
                    break;
                }
            }
            p = next;
        }
        if (p == NULL) {
            port->active = 0;
        }
    }
}
