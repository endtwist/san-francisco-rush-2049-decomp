/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E408
 *   ROM addr : 0x8008E408   size: 1544 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_func_8008E408/func_8008E408.c (byte-matched; lock src/blob/groups/frontier_func_8008E408/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_8008E408.c (see docs/058). */
#include "pp_rt.h"

static void pp_attach(u32 o);
void pp_func_8008E408(s16 idx, u32 type);

static /* attach @ 0x00000000: mechanically ported by port.py */
void pp_attach(u32 o)
{
    {
        s32 h;
        h = (s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(s32)pp_ld_u16(0x8014295Au + (u32)pp_ld_s16(o + 86 /*Obj.h86*/) * 2u)), pp_ai(o + 4 /*Obj.m*/), pp_ai((u32)(s16)-1), pp_ai(262144));
        pp_st_s32(o + 52 /*Obj.w52*/, h);
    }
}

/* func_8008E408 @ 0x8008E408: mechanically ported by port.py */
void pp_func_8008E408(s16 idx, u32 type)
{
    PP_FRAME(_fp, 48);
    {
        u32 car;
        s32 flags;
        s32 i;
        s32 j;
        f32 r;
        s32 pB1;
        f32 scale;
        s32 pC1;
        s32 pC2;
        s32 pC3;
        s32 pC4;
        s32 pC5;
        s32 pC6;
        s32 pC7;
        s16 speed;
        s16 aspeed;
        s32 pD1;
        s32 pD2;
        u32 o;
        s32 snap;
        s32 pE1;
        s32 pE2;
        s32 pE3;
        s32 pF0;
        s32 pF1;
        s32 pF2;
        s32 pF3;
        s32 pF4;
        car = 0x80152818u + (u32)idx * 952u;
        snap = pp_ld_s32(0x80117498u);
        speed = (s16)(pp_ld_s16(car + 248 /*Car.h248*/) >> 2);
        aspeed = pp_f2i_s16(fabsf((f32)speed));
        if (type > 3)
            ;
        switch (type)
            {
                case ((u32)0):
                    if (pp_ld_u32(0x801392D8u + (u32)idx * 4u) & 256)
                        return;
                pp_st_u32(0x801392D8u + (u32)idx * 4u, pp_ld_u32(0x801392D8u + (u32)idx * 4u) | 256);
                break;
                case ((u32)1):
                    if (pp_ld_u32(0x801392D8u + (u32)idx * 4u) & 512)
                        return;
                pp_st_u32(0x801392D8u + (u32)idx * 4u, pp_ld_u32(0x801392D8u + (u32)idx * 4u) | 512);
                break;
                case ((u32)2):
                    if (pp_ld_u32(0x801392D8u + (u32)idx * 4u) & 1024)
                        return;
                pp_st_u32(0x801392D8u + (u32)idx * 4u, pp_ld_u32(0x801392D8u + (u32)idx * 4u) | 1024);
                break;
                case ((u32)3):
                    if (pp_ld_u32(0x801392D8u + (u32)idx * 4u) & 2048)
                        return;
                pp_st_u32(0x801392D8u + (u32)idx * 4u, pp_ld_u32(0x801392D8u + (u32)idx * 4u) | 2048);
                break;
            }
        o = pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai(0x8013F1E0u));
        if (o == 0)
            return;
        pp_st_f32(o + 64 /*Obj.f64*/, 0.0333333f);
        pp_st_s16(o + 84 /*Obj.h84*/, idx);
        pp_st_s32(o + 80 /*Obj.w80*/, flags = (s32)((type << 17) | 16));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 20 /*Car.dir*/ + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 20 /*Car.dir*/ + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(car + 20 /*Car.dir*/ + 2 * 4u));
        pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(_fp + 0));
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(_fp + 0), pp_ai(_fp + 12));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 12), pp_ai(o + 4 /*Obj.m*/));
        if (aspeed < 90)
            {
                if (speed < 0)
                    {
                        scale = ((f32)aspeed / 7.0e1f) * 0.75f + 0.25f;
                    }
                else
                    {
                        scale = ((f32)aspeed / 9.0e1f) * 0.85f + 0.15f;
                    }
                for (i = 0; i < 3; i++)
                    {
                        for (j = 0; j < 3; j++)
                            {
                                pp_st_f32(o + 4 /*Obj.m*/ + (u32)i * 12u + (u32)j * 4u, pp_ld_f32(o + 4 /*Obj.m*/ + (u32)i * 12u + (u32)j * 4u) * scale);
                            }
                    }
            }
        pp_st_f32(o + 40 /*Obj.pos*/ + 0 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 0 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 1 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 2 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 2 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 0 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 0 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 1 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 1 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 2 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 2 * 4u));
        r = pp_call_f(0x8008B2E4u, "f", "func_8008B2E4", 1, pp_af(1.0f)) - 0.5f;
        pp_st_s16(o + 86 /*Obj.h86*/, 0);
        pp_st_f32(o + 68 /*Obj.vel*/ + 0 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 0 * 4u) * r);
        pp_st_f32(o + 68 /*Obj.vel*/ + 1 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 1 * 4u) * r);
        pp_st_f32(o + 68 /*Obj.vel*/ + 2 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 2 * 4u) * r);
        pp_st_f32(o + 40 /*Obj.pos*/ + 0 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 0 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 0 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 1 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 1 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 2 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 2 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 2 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 1 * 4u) + 1.25f);
        pp_st_s32(o + 52 /*Obj.w52*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(s32)pp_ld_u16(0x8014295Au + 0 * 2u)), pp_ai(o + 4 /*Obj.m*/), pp_ai((u32)(s16)-1), pp_ai(262144)));
        if (snap != pp_ld_s32(0x80117498u))
            ;
        o = pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai(0x8013F1E0u));
        if (o == 0)
            return;
        pp_st_f32(o + 64 /*Obj.f64*/, 0.0333333f);
        pp_st_s32(o + 80 /*Obj.w80*/, flags);
        pp_st_s16(o + 84 /*Obj.h84*/, idx);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 12), pp_ai(o + 4 /*Obj.m*/));
        if (aspeed < 90)
            {
                for (i = 0; i < 3; i++)
                    {
                        for (j = 0; j < 3; j++)
                            {
                                pp_st_f32(o + 4 /*Obj.m*/ + (u32)i * 12u + (u32)j * 4u, pp_ld_f32(o + 4 /*Obj.m*/ + (u32)i * 12u + (u32)j * 4u) * scale);
                            }
                    }
            }
        pp_st_f32(o + 40 /*Obj.pos*/ + 0 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 0 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 1 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 2 * 4u, pp_ld_f32(car + 116 /*Car.wheel*/ + type * 12u + 2 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 0 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 0 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 1 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 1 * 4u));
        pp_st_f32(o + 68 /*Obj.vel*/ + 2 * 4u, pp_ld_f32(car + 44 /*Car.vel*/ + 2 * 4u));
        r = pp_call_f(0x8008B2E4u, "f", "func_8008B2E4", 1, pp_af(1.0f)) - 0.5f;
        pp_st_s16(o + 86 /*Obj.h86*/, 4);
        pp_st_f32(o + 68 /*Obj.vel*/ + 0 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 0 * 4u) * r);
        pp_st_f32(o + 68 /*Obj.vel*/ + 1 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 1 * 4u) * r);
        pp_st_f32(o + 68 /*Obj.vel*/ + 2 * 4u, pp_ld_f32(o + 68 /*Obj.vel*/ + 2 * 4u) * r);
        pp_st_f32(o + 40 /*Obj.pos*/ + 0 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 0 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 0 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 1 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 1 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 2 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 2 * 4u) + pp_ld_f32(o + 68 /*Obj.vel*/ + 2 * 4u));
        pp_st_f32(o + 40 /*Obj.pos*/ + 1 * 4u, pp_ld_f32(o + 40 /*Obj.pos*/ + 1 * 4u) + 1.25f);
        pp_attach(o);
    }
}

PPRet pp_thunk_func_8008E408(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008E408((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008E408 = { "func_8008E408", 0x8008E408u, "ii", 'v', 32, pp_thunk_func_8008E408, 'g' };
