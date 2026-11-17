/*
 * guOrtho — libultra guOrtho: builds an orthographic projection matrix (fixed-point Mtx).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80008BB4.
 *
 * ROM: 0x80008BB4  guOrtho (libultra)
 */
#include "pp_rt.h"

static void pp_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void pp_guOrtho(u32 m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);

static /* guOrthoF @ 0x80008A60 */
void pp_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80009394u, "i", "guMtxIdentF", 1, pp_ai(mf));
        pp_st_f32(mf + 0 * 16u + 0 * 4u, (f32)2 / (r - l));
        pp_st_f32(mf + 1 * 16u + 1 * 4u, (f32)2 / (t - b));
        pp_st_f32(mf + 2 * 16u + 2 * 4u, (f32)-2 / (f - n));
        pp_st_f32(mf + 3 * 16u + 0 * 4u, -(r + l) / (r - l));
        pp_st_f32(mf + 3 * 16u + 1 * 4u, -(t + b) / (t - b));
        pp_st_f32(mf + 3 * 16u + 2 * 4u, -(f + n) / (f - n));
        pp_st_f32(mf + 3 * 16u + 3 * 4u, (f32)1);
        for (i = 0; i < 4; i++)
            for (j = 0; j < 4; j++)
                pp_st_f32(mf + (u32)i * 16u + (u32)j * 4u, pp_ld_f32(mf + (u32)i * 16u + (u32)j * 4u) * scale);
    }
}

/* guOrtho @ 0x80008BB4 */
void pp_guOrtho(u32 m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    PP_FRAME(_fp, 64);
    {
        pp_guOrthoF(_fp + 0, l, r, b, t, n, f, scale);
        pp_call_v(0x800091E0u, "ii", "guMtxF2L", 2, pp_ai(_fp + 0), pp_ai(m));
    }
}

PPRet pp_thunk_guOrtho(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guOrtho(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f);
    return r;
}
const PPPortInfo pp_info_guOrtho = { "guOrtho", 0x80008BB4u, "ifffffff", 'v', 32, pp_thunk_guOrtho, 'g' };
