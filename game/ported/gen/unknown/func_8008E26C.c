/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E26C
 *   ROM addr : 0x8008E26C   size: 300 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E26C.c (byte-matched; lock src/blob/func_8008E26C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008E26C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008E26C(s32 a, u32 b, s16 parent, s32 d);

/* func_8008E26C @ 0x8008E26C: mechanically ported by port.py */
s32 pp_func_8008E26C(s32 a, u32 b, s16 parent, s32 d)
{
    {
        u32 e;
        s32 i;
        s32 off;
        for ((i = (s32)(0)); (i < pp_ld_s32(0x80156990u)); (i++))
            {
                if ((((s32)(pp_ld_u16(((0x8012E700u + (u32)(i) * 68u) + 20 /*Ent.id*/)))) == 65535))
                    {
                        break;
                    }
            }
        (off = (s32)(((s32)((((u32)(i)) * 68u)))));
        if ((i == pp_ld_s32(0x80156990u)))
            {
                ({ u32 _t1 = 0x80156990u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
            }
        if ((pp_ld_s32(0x801569A8u) < pp_ld_s32(0x80156990u)))
            {
                pp_st_s32(0x801569A8u, pp_ld_s32(0x80156990u));
            }
        (e = (u32)(((u32)((((u32)(((u32)(0x8012E700u))) + (u32)(off) * 1u))))));
        pp_st_s32((e + 0 /*Ent.w0*/), d);
        pp_st_s32((e + 4 /*Ent.w4*/), 0);
        pp_st_u32((e + 8 /*Ent.owner*/), b);
        pp_st_f32((e + 12 /*Ent.scaleA*/), 0x1.0000000000000p+0f);
        pp_st_f32((e + 16 /*Ent.scaleB*/), 0x1.0000000000000p+0f);
        pp_st_u16((e + 20 /*Ent.id*/), ((u16)(a)));
        pp_st_s16(((e + 22 /*Ent.link*/) + (u32)(0) * 2u), ((s16)((-1))));
        pp_st_s16(((e + 22 /*Ent.link*/) + (u32)(1) * 2u), ((s16)((-1))));
        pp_st_s16(((e + 22 /*Ent.link*/) + (u32)(2) * 2u), ((s16)((-1))));
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(0) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(1) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(2) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(3) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(4) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(5) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(6) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(7) * 4u), 0);
        pp_st_s32(((e + 28 /*Ent.w28*/) + (u32)(8) * 4u), 0);
        pp_call_v(0x8008E19Cu, "ii", "render_mode_select", 2, pp_ai((u32)(((s16)(i)))), pp_ai((u32)(parent)));
        if (((i < 0) || (i >= pp_ld_s32(0x80156990u))))
            {
                ;
            }
        return ((s32)(((s16)(i))));
    }
}

PPRet pp_thunk_func_8008E26C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008E26C((s32)a[0].v.i, (u32)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008E26C = { "func_8008E26C", 0x8008E26Cu, "iiii", 'i', 32, pp_thunk_func_8008E26C, 'g' };
