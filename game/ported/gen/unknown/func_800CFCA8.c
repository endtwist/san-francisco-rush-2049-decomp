/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CFCA8
 *   ROM addr : 0x800CFCA8   size: 324 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800CFCA8.c (byte-matched; lock src/blob/func_800CFCA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CFCA8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CFCA8(void);

/* func_800CFCA8 @ 0x800CFCA8: mechanically ported by port.py */
void pp_func_800CFCA8(void)
{
    {
        u32 temp_a0;
        s16 var_v0;
        f32 new_var;
        u32 temp_f8;
        u32 temp_v1;
        for ((var_v0 = (s16)(((s16)(0)))); (((s32)(var_v0)) < 6); (var_v0++))
            {
                (temp_v1 = (u32)(((u32)(((u32)((((u32)((((u32)((0x8014A250u))))) + (u32)(((((s32)(var_v0)) * 2056))) * 1u))))))));
                if ((((s32)(pp_ld_s16((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(1992) * 1u)))))))) != 0))
                    {
                        (temp_a0 = (u32)((0x80152818u + (u32)(var_v0) * 952u)));
                        if ((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(0) * 1u))))))) != 0))
                            {
                                if ((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(541) * 1u))))))) == 0))
                                    {
                                        pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u), ((u8)((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u))))))) - 1))));
                                        (new_var = (f32)((pp_ld_f32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(1812) * 1u)))))) - pp_ld_f32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(780) * 1u)))))))));
                                        if ((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u))))))) < 0))
                                            {
                                                pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(549) * 1u), ((u8)((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(549) * 1u))))))) + 1))));
                                                if ((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(549) * 1u))))))) & 1))
                                                    {
                                                        pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u), ((u8)(0)));
                                                        pp_st_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u))))), ((s32)(((pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u)))))) & ((~8)))))));
                                                    }
                                                else
                                                    {
                                                        (temp_f8 = (u32)(((u32)(pp_f2i_s32(new_var)))));
                                                        switch (temp_f8)
                                                            {
                                                                default:
                                                                    pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u), ((u8)(0)));
                                                                break;
                                                                case ((u32)(0)):
                                                                    case ((u32)(1)):
                                                                        pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u), ((u8)(2)));
                                                                break;
                                                                case ((u32)(2)):
                                                                    case ((u32)(3)):
                                                                        pp_st_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(548) * 1u), ((u8)(1)));
                                                                break;
                                                            }
                                                        if ((((s32)((((s8)(pp_ld_u8(((temp_a0 + 236 /*.pad0EC*/) + (u32)(621) * 1u))))))) <= 0))
                                                            {
                                                                pp_st_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u))))), ((s32)(((pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u)))))) | 8)))));
                                                            }
                                                    }
                                            }
                                    }
                                else
                                    {
                                        pp_st_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u))))), ((s32)(((pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(2004) * 1u)))))) & ((~8)))))));
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800CFCA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CFCA8();
    return r;
}
const PPPortInfo pp_info_func_800CFCA8 = { "func_800CFCA8", 0x800CFCA8u, "", 'v', 32, pp_thunk_func_800CFCA8, 'g' };
