/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A46C
 *   ROM addr : 0x8008A46C   size: 472 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/rect.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A46C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A46C(s32 x0, s32 y0, s32 x1, s32 y1, u32 color);

/* func_8008A46C @ 0x8008A46C: mechanically ported by port.py */
void pp_func_8008A46C(s32 x0, s32 y0, s32 x1, s32 y1, u32 color)
{
    {
        if ((x0 < pp_ld_s32(0x8012E60Cu)))
            {
                (x0 = (s32)(pp_ld_s32(0x8012E60Cu)));
            }
        if ((y0 < pp_ld_s32(0x8012E668u)))
            {
                (y0 = (s32)(pp_ld_s32(0x8012E668u)));
            }
        if ((x1 > pp_ld_s32(0x8012E610u)))
            {
                (x1 = (s32)(pp_ld_s32(0x8012E610u)));
            }
        if ((y1 > pp_ld_s32(0x8012E674u)))
            {
                (y1 = (s32)(pp_ld_s32(0x8012E674u)));
            }
        if (((x1 < x0) || (y1 < y0)))
            {
                return;
            }
        {
            u32 _g = (u32)(((u32)((({ u32 _t1 = 0x80149438u; u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 8); pp_st_u32(_t1, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((231))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(0)));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 8); pp_st_u32(_t2, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((250))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((0))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((0))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), (((((((u32)(((((((u32)(pp_ld_u8((color + (u32)(0) * 1u)))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)(pp_ld_u8((color + (u32)(1) * 1u)))) & ((u32)(((((1 << (8))) - 1)))))) << (16))))))) | (((u32)(((((((u32)(pp_ld_u8((color + (u32)(2) * 1u)))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)(pp_ld_u8((color + (u32)(3) * 1u)))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
        }
        ;
        pp_st_u8(0x8011EACFu, pp_ld_u8((color + (u32)(3) * 1u)));
        pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai((u32)(color)), pp_ai((u32)((-1))), pp_ai((u32)((-1))), pp_ai((u32)(0)));
        pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)(1)));
        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai((u32)(((u32)(16384)))));
        {
            u32 _g = (u32)(((u32)((({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 8); pp_st_u32(_t3, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((246))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((x1 + 1))))) & ((u32)(((((1 << (10))) - 1)))))) << (14))))))) | (((u32)(((((((u32)((((y1 + 1))))) & ((u32)(((((1 << (10))) - 1)))))) << (2)))))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), (((((u32)(((((((u32)(x0)) & ((u32)(((((1 << (10))) - 1)))))) << (14)))))) | (((u32)(((((((u32)(y0)) & ((u32)(((((1 << (10))) - 1)))))) << (2)))))))));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o + 8); pp_st_u32(_t4, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((231))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(0)));
        }
        ;
        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai((u32)(((u32)(16384)))));
    }
}

PPRet pp_thunk_func_8008A46C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A46C((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008A46C = { "func_8008A46C", 0x8008A46Cu, "iiiii", 'v', 32, pp_thunk_func_8008A46C, 'g' };
