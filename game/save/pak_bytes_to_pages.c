/*
 * pak_bytes_to_pages — converts a byte count to 256-byte pages, rounding up.
 *
 * ROM: 0x800A3508 (16 bytes)
 */
#include "pp_rt.h"

s32 pp_pak_bytes_to_pages(s32 arg0);

s32 pp_pak_bytes_to_pages(s32 arg0)
{
    {
        return (arg0 + 255) >> 8;
    }
}

PPRet pp_thunk_pak_bytes_to_pages(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_bytes_to_pages((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_bytes_to_pages = { "pak_bytes_to_pages", 0x800A3508u, "i", 'i', 32, pp_thunk_pak_bytes_to_pages, 'g' };
