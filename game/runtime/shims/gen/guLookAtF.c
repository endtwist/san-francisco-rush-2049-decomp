/*
 * guLookAtF — libultra guLookAtF: builds a look-at (viewing) matrix as floats.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the boot-segment routine at
 * 0x80008EB0. It is reached through the shim table when the ROM routine is called.
 *
 * ROM: 0x80008EB0  guLookAtF (libultra)
 */
#include "pp_rt.h"

void pp_guLookAtF(u32 mf, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

/* guLookAtF @ 0x80008EB0 */
void pp_guLookAtF(u32 mf, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
    {
        f32 len;
        f32 xLook;
        f32 yLook;
        f32 zLook;
        f32 xRight;
        f32 yRight;
        f32 zRight;
        pp_call_v(0x80009394u, "i", "guMtxIdentF", 1, pp_ai(mf));
        xLook = xAt - xEye;
        yLook = yAt - yEye;
        zLook = zAt - zEye;
        len = (f32)(-1.0 / sqrtf((xLook * xLook + yLook * yLook) + zLook * zLook));
        xLook = xLook * len;
        yLook = yLook * len;
        zLook = zLook * len;
        xRight = yUp * zLook - zUp * yLook;
        yRight = zUp * xLook - xUp * zLook;
        zRight = xUp * yLook - yUp * xLook;
        len = (f32)(1.0 / sqrtf((xRight * xRight + yRight * yRight) + zRight * zRight));
        xRight = xRight * len;
        yRight = yRight * len;
        zRight = zRight * len;
        xUp = yLook * zRight - zLook * yRight;
        yUp = zLook * xRight - xLook * zRight;
        zUp = xLook * yRight - yLook * xRight;
        len = (f32)(1.0 / sqrtf((xUp * xUp + yUp * yUp) + zUp * zUp));
        xUp = xUp * len;
        yUp = yUp * len;
        zUp = zUp * len;
        pp_st_f32(mf + 0 * 16u + 0 * 4u, xRight);
        pp_st_f32(mf + 1 * 16u + 0 * 4u, yRight);
        pp_st_f32(mf + 2 * 16u + 0 * 4u, zRight);
        pp_st_f32(mf + 3 * 16u + 0 * 4u, -((xEye * xRight + yEye * yRight) + zEye * zRight));
        pp_st_f32(mf + 0 * 16u + 1 * 4u, xUp);
        pp_st_f32(mf + 1 * 16u + 1 * 4u, yUp);
        pp_st_f32(mf + 2 * 16u + 1 * 4u, zUp);
        pp_st_f32(mf + 3 * 16u + 1 * 4u, -((xEye * xUp + yEye * yUp) + zEye * zUp));
        pp_st_f32(mf + 0 * 16u + 2 * 4u, xLook);
        pp_st_f32(mf + 1 * 16u + 2 * 4u, yLook);
        pp_st_f32(mf + 2 * 16u + 2 * 4u, zLook);
        pp_st_f32(mf + 3 * 16u + 2 * 4u, -((xEye * xLook + yEye * yLook) + zEye * zLook));
        pp_st_f32(mf + 0 * 16u + 3 * 4u, (f32)0);
        pp_st_f32(mf + 1 * 16u + 3 * 4u, (f32)0);
        pp_st_f32(mf + 2 * 16u + 3 * 4u, (f32)0);
        pp_st_f32(mf + 3 * 16u + 3 * 4u, (f32)1);
    }
}

PPRet pp_thunk_guLookAtF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guLookAtF(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f);
    return r;
}
const PPPortInfo pp_info_guLookAtF = { "guLookAtF", 0x80008EB0u, "ifffffffff", 'v', 32, pp_thunk_guLookAtF, 'g' };
