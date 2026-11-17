/*
 * effect_node_pool_init — builds the effect node free list.
 *
 * Links 100 nodes of 24 bytes at 0x80138880 into a free list (head 0x801392C8,
 * each handle at +6 set to -1), empties the active list 0x801391F0 and zeroes
 * the live count 0x8012E66C.
 *
 * ROM: 0x800B2BDC (216 bytes)
 */
#include "pp_rt.h"

void pp_effect_node_pool_init(void);

/* effect_node_pool_init @ 0x800B2BDC */
void pp_effect_node_pool_init(void)
{
    {
        s32 i;
        pp_st_u32(0x801392C8u, 0x80138880u);
        for (i = 0; i < 99; i++)
            {
                pp_st_u32(0x80138880u + (u32)i * 24u + 0 /*Node.next*/, 0x80138880u + (u32)(i + 1) * 24u);
                pp_st_s16(0x80138880u + (u32)i * 24u + 6 /*Node.field6*/, -1);
            }
        pp_st_u32(0x80138880u + (u32)i * 24u + 0 /*Node.next*/, 0);
        pp_st_s16(0x80138880u + (u32)i * 24u + 6 /*Node.field6*/, -1);
        pp_st_u32(0x801391F0u, 0);
        pp_st_s16(0x8012E66Cu, 0);
    }
}

PPRet pp_thunk_effect_node_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_node_pool_init();
    return r;
}
const PPPortInfo pp_info_effect_node_pool_init = { "effect_node_pool_init", 0x800B2BDCu, "", 'v', 32, pp_thunk_effect_node_pool_init, 'g' };
