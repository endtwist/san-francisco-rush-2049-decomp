/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : bi_reverse
 *   ROM addr : 0x800A8F38   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/inflate/bi_reverse.c (see docs/058). */
#include "pp_rt.h"

u32 pp_bi_reverse(u32 code, s32 len);

/* bi_reverse @ 0x800A8F38: mechanically ported by port.py */
u32 pp_bi_reverse(u32 code, s32 len)
{
    {
        u32 res = 0;
        do
            {
                res = res | (code & 1);
                code = code >> 1, res = res << 1;
            }
        while (--len > 0);
        return res >> 1;
    }
}

PPRet pp_thunk_bi_reverse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_bi_reverse(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_bi_reverse = { "bi_reverse", 0x800A8F38u, "ii", 'i', 32, pp_thunk_bi_reverse, 'g' };
