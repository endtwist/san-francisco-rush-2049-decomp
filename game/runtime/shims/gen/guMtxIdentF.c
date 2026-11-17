/*
 * guMtxIdentF — libultra guMtxIdentF: sets a float 4x4 matrix to the identity.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80009394.
 *
 * ROM: 0x80009394  guMtxIdentF (libultra)
 */
#include "pp_rt.h"

void pp_guMtxIdentF(u32 mtx);

/* guMtxIdentF @ 0x80009394 */
void pp_guMtxIdentF(u32 mtx)
{
    {
        s32 i;
        s32 j;
        f32 one = 1.0f;
        f32 zero = 0.0f;
        for (i = 0; i < 4; i++)
            {
                for (j = 0; j < 4; j++)
                    {
                        if (i == j)
                            {
                                pp_st_f32(mtx + (u32)i * 16u + (u32)j * 4u, one);
                            }
                        else
                            {
                                pp_st_f32(mtx + (u32)i * 16u + (u32)j * 4u, zero);
                            }
                    }
            }
    }
}

PPRet pp_thunk_guMtxIdentF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxIdentF(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxIdentF = { "guMtxIdentF", 0x80009394u, "i", 'v', 32, pp_thunk_guMtxIdentF, 'g' };
