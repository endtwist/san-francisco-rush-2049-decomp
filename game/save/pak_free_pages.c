/*
 * pak_free_pages — free space on a port's pak, in 256-byte pages.
 *
 * Takes the free byte count at record +0x78 (written by osPfsFreeBlocks)
 * and rounds it up to pages.
 *
 * ROM: 0x800A35BC (48 bytes)
 * Native: paks[port].free_bytes (record +0x78); a port outside 0 to 3 returns 0 (the original read whatever lay after the table).
 */
#include "pp_rt.h"
#include "native/types.h"

u32 pp_pak_free_pages(s32 port);

u32 pp_pak_free_pages(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return (u32)(paks[port].free_bytes + 255) >> 8;
}

PPRet pp_thunk_pak_free_pages(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_pak_free_pages((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_free_pages = { "pak_free_pages", 0x800A35BCu, "i", 'i', 32, pp_thunk_pak_free_pages, 'g' };
