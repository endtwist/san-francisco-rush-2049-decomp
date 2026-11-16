/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F7448
 *   ROM addr : 0x800F7448   size: 284 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7448.c (byte-matched; lock src/blob/func_800F7448.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F7448.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F7448(u16 color);

/* func_800F7448 @ 0x800F7448: mechanically ported by port.py */
void pp_func_800F7448(u16 color)
{
    {
        {
            u32 _g = (u32)(((u32)((({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 8); pp_st_u32(_t1, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((231))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(0)));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 8); pp_st_u32(_t2, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((255))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((0))) & ((u32)(((((1 << (3))) - 1)))))) << (21))))))) | (((u32)(((((((u32)((2))) & ((u32)(((((1 << (2))) - 1)))))) << (19))))))) | (((u32)(((((((u32)(((pp_ld_s32(0x8002AFC0u) - 1)))) & ((u32)(((((1 << (12))) - 1)))))) << (0))))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai((u32)(pp_ld_u32(((0x80156C5Cu + (u32)(pp_ld_s8(0x8015F72Du)) * 128u) + 0 /*.buf*/)))))))));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 8); pp_st_u32(_t3, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((247))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(((((((u32)(color)) << 16)) | ((u32)(color)))))));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o + 8); pp_st_u32(_t4, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((246))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((pp_ld_s32(0x8002AFC0u) - 1))))) & ((u32)(((((1 << (10))) - 1)))))) << (14))))))) | (((u32)(((((((u32)((((pp_ld_s32(0x8002AFC4u) - 1))))) & ((u32)(((((1 << (10))) - 1)))))) << (2)))))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), (((((u32)(((((((u32)(((0)))) & ((u32)(((((1 << (10))) - 1)))))) << (14)))))) | (((u32)(((((((u32)(((0)))) & ((u32)(((((1 << (10))) - 1)))))) << (2)))))))));
        }
        ;
        {
            u32 _g = (u32)(((u32)((({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o + 8); pp_st_u32(_t5, _n); _o; })))));
            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((231))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(0)));
        }
        ;
    }
}

PPRet pp_thunk_func_800F7448(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F7448((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F7448 = { "func_800F7448", 0x800F7448u, "i", 'v', 32, pp_thunk_func_800F7448, 'g' };
