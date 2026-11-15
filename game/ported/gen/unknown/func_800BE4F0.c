/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BE4F0
 *   ROM addr : 0x800BE4F0   size: 436 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE4F0.c (byte-matched; lock src/blob/func_800BE4F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BE4F0.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800BE4F0(u32 destination, u32 source);

/* func_800BE4F0 @ 0x800BE4F0: mechanically ported by port.py */
u32 pp_func_800BE4F0(u32 destination, u32 source)
{
    PP_FRAME(_fp, 256);
    {
        u32 ret;
        u32 out;
        u32 in;
        u32 p;
        (ret = (u32)(destination));
        (out = (u32)(destination));
        (in = (u32)(source));
        if (((((s32)(pp_ld_u8(destination))) == 255) || (((s32)(pp_ld_u8(source))) == 255)))
            {
                if ((((s32)(pp_ld_u8(destination))) == 255))
                    {
                        (out++);
                        while (((((s32)(pp_ld_u8((out + (u32)(0) * 1u)))) != 0) || (((s32)(pp_ld_u8((out + (u32)(1) * 1u)))) != 0)))
                            {
                                (out += (u32)(2) * 1u);
                            }
                    }
                else
                    {
                        (p = (u32)((_fp + 0)));
                        while ((((s32)((pp_st_u8((p++), pp_ld_u8((ret++)))))) != 0))
                            {
                            }
                        (ret = (u32)(destination));
                        pp_st_u8((destination++), ((u8)(255)));
                        (out = (u32)(destination));
                        (p = (u32)((_fp + 0)));
                        while ((((s32)(pp_ld_u8(p))) != 0))
                            {
                                pp_st_u8((out++), ((u8)(0)));
                                pp_st_u8((out++), pp_ld_u8((p++)));
                            }
                    }
                if ((((s32)(pp_ld_u8(source))) == 255))
                    {
                        (in++);
                        while (((((s32)(pp_ld_u8((in + (u32)(0) * 1u)))) != 0) || (((s32)(pp_ld_u8((in + (u32)(1) * 1u)))) != 0)))
                            {
                                pp_st_u8((out++), pp_ld_u8((in++)));
                                pp_st_u8((out++), pp_ld_u8((in++)));
                            }
                    }
                else
                    {
                        while (pp_ld_u8(in))
                            {
                                pp_st_u8((out++), ((u8)(0)));
                                pp_st_u8((out++), pp_ld_u8((in++)));
                            }
                    }
                pp_st_u8((out++), ((u8)(0)));
                pp_st_u8(out, ((u8)(0)));
            }
        else
            {
                while (pp_ld_u8(out))
                    {
                        (out++);
                    }
                while ((((s32)((pp_st_u8((out++), pp_ld_u8((in++)))))) != 0))
                    {
                    }
            }
        return ret;
    }
}

PPRet pp_thunk_func_800BE4F0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800BE4F0((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BE4F0 = { "func_800BE4F0", 0x800BE4F0u, "ii", 'i', 32, pp_thunk_func_800BE4F0, 'g' };
