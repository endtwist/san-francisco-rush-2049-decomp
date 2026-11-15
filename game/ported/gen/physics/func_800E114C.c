/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E114C
 *   ROM addr : 0x800E114C   size: 948 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E114C.c (byte-matched; lock src/blob/func_800E114C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E114C.c (see docs/058). */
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
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 40 /*ModelView.A*/) + (u32)(0) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 40 /*ModelView.A*/) + (u32)(1) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 40 /*ModelView.A*/) + (u32)(2) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 64 /*ModelView.V*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
        pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 64 /*ModelView.V*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
        pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 64 /*ModelView.V*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        if ((pp_ld_f32((m + 976 /*ModelView.brake*/)) < 0x1.99999a0000000p-4f))
            {
                if ((fabsf(pp_ld_f32(((m + 64 /*ModelView.V*/) + (u32)(0) * 4u))) < 0x1.99999a0000000p-6f))
                    pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(0) * 4u), 0x0.0p+0f);
                if ((fabsf(pp_ld_f32(((m + 64 /*ModelView.V*/) + (u32)(2) * 4u))) < 0x1.99999a0000000p-6f))
                    pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(2) * 4u), 0x0.0p+0f);
            }
        if ((((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*ModelView.node*/))) * 952u) + 857 /*Car952.mode*/)))) != 2))
            pp_st_f32((m + 1008 /*ModelView.magvel*/), pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((m + 64 /*ModelView.V*/)))));
        if ((pp_ld_f32((m + 1008 /*ModelView.magvel*/)) > 0x1.2c00000000000p+8f))
            {
                (velfact = (f32)((0x1.2c00000000000p+8f / pp_ld_f32((m + 1008 /*ModelView.magvel*/)))));
                ({ u32 _t1 = ((m + 64 /*ModelView.V*/) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(velfact))); });
                ({ u32 _t2 = ((m + 64 /*ModelView.V*/) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(velfact))); });
                ({ u32 _t3 = ((m + 64 /*ModelView.V*/) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(velfact))); });
                return;
            }
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 52 /*ModelView.AA*/) + (u32)(0) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 52 /*ModelView.AA*/) + (u32)(1) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 52 /*ModelView.AA*/) + (u32)(2) * 4u)) * pp_ld_f32((m + 1588 /*ModelView.dt*/))));
        if ((pp_ld_f32((m + 1616 /*ModelView.damping*/)) != 0x0.0p+0f))
            {
                ({ u32 _t4 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(0) * 4u)) * 0x1.99999a0000000p-6f)))); });
                ({ u32 _t5 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(1) * 4u)) * 0x1.99999a0000000p-6f)))); });
                ({ u32 _t6 = ((_fp + 0) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(2) * 4u)) * 0x1.99999a0000000p-6f)))); });
            }
        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        if (((((((pp_ld_f32(((m + 1516 /*ModelView.contact*/) + (u32)(0) * 4u)) > ((f32)(0))) && (pp_ld_f32(((m + 1516 /*ModelView.contact*/) + (u32)(1) * 4u)) > ((f32)(0)))) && (pp_ld_f32(((m + 1516 /*ModelView.contact*/) + (u32)(2) * 4u)) > ((f32)(0)))) && (pp_ld_f32(((m + 1516 /*ModelView.contact*/) + (u32)(3) * 4u)) > ((f32)(0))))) || ((s32)(pp_ld_s8((m + 1600 /*ModelView.sliding*/))))))
            {
                (speed = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((m + 76 /*ModelView.W*/))))));
                (speed = (f32)((speed * speed)));
                if (pp_ld_s8((m + 1600 /*ModelView.sliding*/)))
                    (coef = (f32)(pp_ld_f32(0x80114188u)));
                else
                    (coef = (f32)(pp_ld_f32(0x80114184u)));
                (speed = (f32)((speed * coef)));
                ({ u32 _t7 = ((m + 76 /*ModelView.W*/) + (u32)(0) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(0) * 4u)) * speed)))); });
                ({ u32 _t8 = ((m + 76 /*ModelView.W*/) + (u32)(1) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(1) * 4u)) * speed)))); });
                ({ u32 _t9 = ((m + 76 /*ModelView.W*/) + (u32)(2) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) - (f32)((pp_ld_f32(((m + 76 /*ModelView.W*/) + (u32)(2) * 4u)) * speed)))); });
            }
        if (((pp_ld_f32((m + 1008 /*ModelView.magvel*/)) < 0x1.8000000000000p+1f) && (((pp_ld_f32((m + 980 /*ModelView.throttle*/)) > 0x1.0000000000000p-1f) || (pp_ld_f32((m + 764 /*ModelView.up*/)) < 0x0.0p+0f)))))
            {
                pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(0) * 4u), 0x0.0p+0f);
                pp_st_f32(((m + 64 /*ModelView.V*/) + (u32)(2) * 4u), 0x0.0p+0f);
            }
        if (((pp_ld_f32((m + 1008 /*ModelView.magvel*/)) < 0x1.8000000000000p+1f) && (pp_ld_f32((m + 764 /*ModelView.up*/)) < (-0x1.8000000000000p-1f))))
            {
                if ((pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((m + 76 /*ModelView.W*/)))) < 0x1.0000000000000p-1f))
                    {
                        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(0) * 4u), 0x0.0p+0f);
                        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(1) * 4u), 0x0.0p+0f);
                        pp_st_f32(((m + 76 /*ModelView.W*/) + (u32)(2) * 4u), 0x0.0p+0f);
                    }
            }
    }
}

PPRet pp_thunk_func_800E114C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E114C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E114C = { "func_800E114C", 0x800E114Cu, "i", 'v', 32, pp_thunk_func_800E114C, 'g' };
