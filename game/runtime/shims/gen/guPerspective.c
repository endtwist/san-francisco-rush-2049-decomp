/*
 * guPerspective — libultra guPerspective: builds a perspective projection matrix (fixed-point Mtx).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80008E50.
 *
 * ROM: 0x80008E50  guPerspective (libultra)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_guPerspectiveF(u32 mf, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void pp_guPerspective(u32 m, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);

static /* guPerspectiveF @ 0x80008C20 */
void pp_guPerspectiveF(u32 mf, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    {
        f32 cot;
        s32 i;
        s32 j;
        guMtxIdentF(mf);
        fovy = (f32)(fovy * LD(gOrthoScale));
        cot = rom_cosf(fovy / (f32)2) / rom_sinf(fovy / (f32)2);
        pp_st_f32(mf + 0 * 16u + 0 * 4u, cot / aspect);
        pp_st_f32(mf + 1 * 16u + 1 * 4u, cot);
        pp_st_f32(mf + 2 * 16u + 2 * 4u, (near + far) / (near - far));
        pp_st_f32(mf + 2 * 16u + 3 * 4u, (f32)-1);
        pp_st_f32(mf + 3 * 16u + 2 * 4u, (((f32)2 * near) * far) / (near - far));
        pp_st_f32(mf + 3 * 16u + 3 * 4u, (f32)0);
        for (i = 0; i < 4; i++)
            for (j = 0; j < 4; j++)
                pp_st_f32(mf + (u32)i * 16u + (u32)j * 4u, pp_ld_f32(mf + (u32)i * 16u + (u32)j * 4u) * scale);
        if (perspNorm != 0)
            {
                if (near + far <= 2.0)
                    {
                        pp_st_u16(perspNorm, 65535);
                    }
                else
                    {
                        pp_st_u16(perspNorm, pp_f2i_u16((2.0 * 65536.0) / (near + far)));
                        if (pp_ld_u16(perspNorm) <= 0)
                            pp_st_u16(perspNorm, 1);
                    }
            }
    }
}

/* guPerspective @ 0x80008E50 */
void pp_guPerspective(u32 m, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    PP_FRAME(_fp, 64);
    {
        pp_guPerspectiveF(_fp + 0, perspNorm, fovy, aspect, near, far, scale);
        guMtxF2L(_fp + 0, m);
    }
}

PPRet pp_thunk_guPerspective(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guPerspective(a[0].v.i, a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_guPerspective = { "guPerspective", 0x80008E50u, "iifffff", 'v', 32, pp_thunk_guPerspective, 'g' };
