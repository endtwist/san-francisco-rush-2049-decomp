/*
 * pak_port_dirty_refresh — clears a port's modified flag when nothing is.
 *
 * If the port's modified byte (record +11) is set, walks the port's note
 * list (0x80144D68 + index * 16) and stops at the first note that has an
 * image (+72) and whose file entry has its modified byte (+0x85 +
 * file * 40) set. If no such note exists, clears the port's modified
 * byte.
 *
 * ROM: 0x800A1BB4 (184 bytes)
 * Native: the port record is paks[port] (file_on[] is the extension member of the 16 file entries); the note list is pak_note_lists[port].head, a chain of PakNoteHandle -> PakNote (heap_types.spec); a port or a file index out of range is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_pak_port_dirty_refresh(s32 index);

/* The port's note list links note handles (PakNoteHandle) to the note records (PakNote: next handle, the file entry in use, enabled flag); the
 * file entry's `modified` byte is paks[port].file_on[file]. A file index outside the 16 entries is a fault. */
void pp_pak_port_dirty_refresh(s32 index)
{
    PakState *port = &NAT_AT(paks, index);
    PakNoteHandle *p;
    PakNote *data;
    PakNoteHandle *next;

    if (port->active != 0) {
        p = pak_note_lists[index].head;
        while (p != NULL) {
            data = p->note;
            next = data->next;
            if (data->enabled != 0) {
                if (NAT_AT(port->file_on, data->file) != 0) {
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

PPRet pp_thunk_pak_port_dirty_refresh(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_port_dirty_refresh((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_port_dirty_refresh = { "pak_port_dirty_refresh", 0x800A1BB4u, "i", 'v', 32, pp_thunk_pak_port_dirty_refresh, 'g' };
