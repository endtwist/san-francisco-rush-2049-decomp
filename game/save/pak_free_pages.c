/*
 * pak_free_pages — free space on a port's pak, in 256-byte pages.
 *
 * Takes the free byte count at record +0x78 (written by osPfsFreeBlocks)
 * and rounds it up to pages.
 *
 * ROM: 0x800A35BC (48 bytes)
 */
#include "pp_rt.h"

u32 pp_pak_free_pages(s32 arg0);

u32 pp_pak_free_pages(s32 arg0)
{
    {
        return (u32)(pp_ld_s32((u32)(arg0 * 772) + 2148794368u + 16552 * 1u) + 255) >> 8;
    }
}

PPRet pp_thunk_pak_free_pages(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_pak_free_pages((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_free_pages = { "pak_free_pages", 0x800A35BCu, "i", 'i', 32, pp_thunk_pak_free_pages, 'g' };
