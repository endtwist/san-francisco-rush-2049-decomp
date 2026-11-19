/*
 * pak_free_notes_count — number of unused note slots on a port.
 *
 * Counts the 16 file entries of the port's 772-byte record whose size
 * word (+140 + k * 40) is zero.
 *
 * ROM: 0x800A3518 (128 bytes)
 * Native: the 16 file entries of a port record are the extension member paks[port].file_size[k] (heap_types.spec: N64 stride 40 from +140); a port outside the four is a fault (NAT_AT).
 */
#include "pp_rt.h"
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

PPRet pp_thunk_pak_free_notes_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_free_notes_count((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_free_notes_count = { "pak_free_notes_count", 0x800A3518u, "i", 'i', 32, pp_thunk_pak_free_notes_count, 'g' };
