/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_bytes_to_pages
 *   ROM addr : 0x800A3508   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A3508.c (byte-matched; lock src/blob/func_800A3508.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_bytes_to_pages.c (see docs/058). */
#include "pp_rt.h"

s32 pp_pak_bytes_to_pages(s32 arg0);

/* pak_bytes_to_pages @ 0x800A3508: mechanically ported by port.py */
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
