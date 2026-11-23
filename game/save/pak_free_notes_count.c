/*
 * pak_free_notes_count — number of unused note slots on a port.
 *
 * Counts the 16 file entries of the port whose size is zero. A port outside the four records is a fault.
 *
 * ROM: 0x800A3518 (128 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

s32 pp_pak_free_notes_count(s32 i);

s32 pp_pak_free_notes_count(s32 i)
{
    PakState *port = &NAT_AT(paks, i);
    s32 n = 0;
    s32 k;

    for (k = 0; k < 16; k++) {
        if (port->file_size[k] == 0) {
            n++;
        }
    }
    return n;
}
