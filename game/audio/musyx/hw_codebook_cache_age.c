/*
 * hw_codebook_cache_age — MusyX hardware layer: ages the ADPCM codebook
 * cache.
 *
 * Decrements the non-zero countdown of every node on the active list (head
 * 0x80038344). A node whose countdown is 0 may be recycled by
 * hw_codebook_fetch().
 *
 * ROM: 0x80012200 (52 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_codebook_cache_age(void);

void pp_hw_codebook_cache_age(void)
{
    {
        u32 node;
        for (node = LD(g_active); node != 0; node = pp_ld_u32(node + 0 /*AudioNode.next*/))
            {
                if (pp_ld_u16(node + 16 /*AudioNode.countdown*/) != 0)
                    {
                        pp_st_u16(node + 16 /*AudioNode.countdown*/, (u16)(pp_ld_u16(node + 16 /*AudioNode.countdown*/) - 1));
                    }
            }
    }
}

PPRet pp_thunk_hw_codebook_cache_age(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_codebook_cache_age();
    return r;
}
const PPPortInfo pp_info_hw_codebook_cache_age = { "hw_codebook_cache_age", 0x80012200u, "", 'v', 32, pp_thunk_hw_codebook_cache_age, 'g' };
