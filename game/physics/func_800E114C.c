/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E114C
 *   ROM addr : 0x800E114C   size: 948 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E114C.c (byte-matched; lock src/blob/func_800E114C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800E114C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E114C(u32 m);

/* func_800E114C @ 0x800E114C: mechanically ported by port.py */
void pp_func_800E114C(u32 m)
{
    PP_FRAME(_fp, 16);
    {
        f32 velfact;
        f32 speed;
        f32 coef;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 40 /*ModelView.A*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 40 /*ModelView.A*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 40 /*ModelView.A*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        pp_st_f32(m + 64 /*ModelView.V*/ + 0 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
        pp_st_f32(m + 64 /*ModelView.V*/ + 1 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
        pp_st_f32(m + 64 /*ModelView.V*/ + 2 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
        if (pp_ld_f32(m + 976 /*ModelView.brake*/) < 0.1f)
            {
                if (fabsf(pp_ld_f32(m + 64 /*ModelView.V*/ + 0 * 4u)) < 0.025f)
                    pp_st_f32(m + 64 /*ModelView.V*/ + 0 * 4u, 0.0f);
                if (fabsf(pp_ld_f32(m + 64 /*ModelView.V*/ + 2 * 4u)) < 0.025f)
                    pp_st_f32(m + 64 /*ModelView.V*/ + 2 * 4u, 0.0f);
            }
        if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(m + 1990 /*ModelView.node*/) * 952u + 857 /*Car952.mode*/) != 2)
            pp_st_f32(m + 1008 /*ModelView.magvel*/, pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(m + 64 /*ModelView.V*/)));
        if (pp_ld_f32(m + 1008 /*ModelView.magvel*/) > 3.0e2f)
            {
                velfact = 3.0e2f / pp_ld_f32(m + 1008 /*ModelView.magvel*/);
                pp_st_f32(m + 64 /*ModelView.V*/ + 0 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 0 * 4u) * velfact);
                pp_st_f32(m + 64 /*ModelView.V*/ + 1 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 1 * 4u) * velfact);
                pp_st_f32(m + 64 /*ModelView.V*/ + 2 * 4u, pp_ld_f32(m + 64 /*ModelView.V*/ + 2 * 4u) * velfact);
                return;
            }
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 52 /*ModelView.AA*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 52 /*ModelView.AA*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 52 /*ModelView.AA*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*ModelView.dt*/));
        if (pp_ld_f32(m + 1616 /*ModelView.damping*/) != 0.0f)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 0 * 4u) * 0.025f);
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 1 * 4u) * 0.025f);
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 2 * 4u) * 0.025f);
            }
        pp_st_f32(m + 76 /*ModelView.W*/ + 0 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
        pp_st_f32(m + 76 /*ModelView.W*/ + 1 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
        pp_st_f32(m + 76 /*ModelView.W*/ + 2 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
        if ((pp_ld_f32(m + 1516 /*ModelView.contact*/ + 0 * 4u) > (f32)0 && pp_ld_f32(m + 1516 /*ModelView.contact*/ + 1 * 4u) > (f32)0 && pp_ld_f32(m + 1516 /*ModelView.contact*/ + 2 * 4u) > (f32)0 && pp_ld_f32(m + 1516 /*ModelView.contact*/ + 3 * 4u) > (f32)0) || pp_ld_s8(m + 1600 /*ModelView.sliding*/))
            {
                speed = pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(m + 76 /*ModelView.W*/));
                speed = speed * speed;
                if (pp_ld_s8(m + 1600 /*ModelView.sliding*/))
                    coef = pp_ld_f32(0x80114188u);
                else
                    coef = pp_ld_f32(0x80114184u);
                speed = speed * coef;
                pp_st_f32(m + 76 /*ModelView.W*/ + 0 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 0 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 0 * 4u) * speed);
                pp_st_f32(m + 76 /*ModelView.W*/ + 1 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 1 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 1 * 4u) * speed);
                pp_st_f32(m + 76 /*ModelView.W*/ + 2 * 4u, pp_ld_f32(m + 76 /*ModelView.W*/ + 2 * 4u) - pp_ld_f32(m + 76 /*ModelView.W*/ + 2 * 4u) * speed);
            }
        if (pp_ld_f32(m + 1008 /*ModelView.magvel*/) < 3.0f && (pp_ld_f32(m + 980 /*ModelView.throttle*/) > 0.5f || pp_ld_f32(m + 764 /*ModelView.up*/) < 0.0f))
            {
                pp_st_f32(m + 64 /*ModelView.V*/ + 0 * 4u, 0.0f);
                pp_st_f32(m + 64 /*ModelView.V*/ + 2 * 4u, 0.0f);
            }
        if (pp_ld_f32(m + 1008 /*ModelView.magvel*/) < 3.0f && pp_ld_f32(m + 764 /*ModelView.up*/) < -0.75f)
            {
                if (pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(m + 76 /*ModelView.W*/)) < 0.5f)
                    {
                        pp_st_f32(m + 76 /*ModelView.W*/ + 0 * 4u, 0.0f);
                        pp_st_f32(m + 76 /*ModelView.W*/ + 1 * 4u, 0.0f);
                        pp_st_f32(m + 76 /*ModelView.W*/ + 2 * 4u, 0.0f);
                    }
            }
    }
}

PPRet pp_thunk_func_800E114C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E114C(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E114C = { "func_800E114C", 0x800E114Cu, "i", 'v', 32, pp_thunk_func_800E114C, 'g' };
