/*
 * pak_free_notes_count — number of unused note slots on a port.
 *
 * Counts the 16 file entries of the port's 772-byte record whose size
 * word (+140 + k * 40) is zero.
 *
 * ROM: 0x800A3518 (128 bytes)
 */
#include "pp_rt.h"

s32 pp_pak_free_notes_count(s32 i);

s32 pp_pak_free_notes_count(s32 i)
{
    {
        s32 n = 0;
        s32 k;
        u32 c = 0x80144030u + (u32)i * 772u;
        for (k = 0; k < 16; k++)
            {
                if (pp_ld_s32(c + 140 /*.e*/ + (u32)k * 40u + 0 /*.v*/) == 0)
                    {
                        n++;
                    }
            }
        return n;
    }
}

PPRet pp_thunk_pak_free_notes_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_free_notes_count((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_free_notes_count = { "pak_free_notes_count", 0x800A3518u, "i", 'i', 32, pp_thunk_pak_free_notes_count, 'g' };
