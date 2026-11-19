/*
 * guLookAtF — libultra guLookAtF: builds a look-at (viewing) matrix as floats.
 *
 * Host copy of the byte-matched C for the boot-segment routine at 0x80008EB0. It is reached through the shim table when the ROM routine
 * is called.
 *
 * ROM: 0x80008EB0  guLookAtF (libultra)
 * Native: the matrix is `f32 mf[4][4]` (the thunk copies the 16 words into a registered buffer, nat_nb.h, and writes all 16 back: the
 * identity the guMtxIdentF call leaves in the state is overwritten by the result). guMtxIdentF stays a registry call (the call log).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "rom_calls.h"

void pp_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

/* guLookAtF @ 0x80008EB0 */
void pp_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
    f32 len;
    f32 xLook;
    f32 yLook;
    f32 zLook;
    f32 xRight;
    f32 yRight;
    f32 zRight;
    guMtxIdentF(nat_map_n64(mf));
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
    mf[0][0] = xRight;
    mf[1][0] = yRight;
    mf[2][0] = zRight;
    mf[3][0] = -((xEye * xRight + yEye * yRight) + zEye * zRight);
    mf[0][1] = xUp;
    mf[1][1] = yUp;
    mf[2][1] = zUp;
    mf[3][1] = -((xEye * xUp + yEye * yUp) + zEye * zUp);
    mf[0][2] = xLook;
    mf[1][2] = yLook;
    mf[2][2] = zLook;
    mf[3][2] = -((xEye * xLook + yEye * yLook) + zEye * zLook);
    mf[0][3] = (f32)0;
    mf[1][3] = (f32)0;
    mf[2][3] = (f32)0;
    mf[3][3] = (f32)1;
}

PPRet pp_thunk_guLookAtF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *mf = nb_load_f32(a[0].v.i, 16, NULL);
    pp_guLookAtF((f32 (*)[4])mf, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f);
    {
        u32 i;
        for (i = 0; i < 16; i++) nb_put_f32(a[0].v.i + 4 * i, mf[i]);
    }
    nb_free(mf);
    return r;
}
const PPPortInfo pp_info_guLookAtF = { "guLookAtF", 0x80008EB0u, "ifffffffff", 'v', 32, pp_thunk_guLookAtF, 'g' };
