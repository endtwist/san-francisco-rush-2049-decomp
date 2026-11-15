/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008BEA4
 *   ROM addr : 0x8008BEA4   size: 464 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008BEA4.c (byte-matched; lock src/blob/func_8008BEA4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008BEA4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008BEA4(u32 in, s16 flag);

/* func_8008BEA4 @ 0x8008BEA4: mechanically ported by port.py */
void pp_func_8008BEA4(u32 in, s16 flag)
{
    {
        s32 i;
        u32 o;
        s32 ok;
        (i = (s32)(((s32)(pp_ld_s16((in + 8 /*.idx*/))))));
        (ok = (s32)(((((pp_ld_u32(((0x80152900u + (u32)(i) * 952u) + 0 /*.flags*/)) & ((u32)(4096)))) != ((u32)(0))) && (((pp_ld_u32(((0x80152900u + (u32)(i) * 952u) + 0 /*.flags*/)) & ((u32)(16)))) == ((u32)(0))))));
        (o = (u32)(pp_ld_u32(((0x8013FEF4u + (u32)(i) * 24u) + 0 /*.o*/))));
        if (((((s32)(flag)) == 0) || (!ok)))
            {
                if (((((s32)(pp_ld_s8(0x8014978Cu))) == 3) || (((s32)(pp_ld_s8(0x8014978Cu))) == 5)))
                    {
                        do
                            {
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(0) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(0) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(1) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(1) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(2) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(2) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(3) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(3) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(4) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(4) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(5) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(5) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(6) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(6) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(7) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(7) * 2u)));
                            }
                        while (0);
                    }
                else
                    {
                        do
                            {
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(0) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(0) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(1) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(1) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(2) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(2) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(3) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(3) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(4) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(4) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(5) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(5) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(6) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(6) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(7) * 2u), pp_ld_u16((0x8011B57Cu + (u32)(7) * 2u)));
                            }
                        while (0);
                    }
            }
        else
            {
                if (((((s32)(pp_ld_s8(0x8014978Cu))) == 3) || (((s32)(pp_ld_s8(0x8014978Cu))) == 5)))
                    {
                        do
                            {
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(0) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(0) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(1) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(1) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(2) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(2) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(3) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(3) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(4) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(4) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(5) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(5) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(6) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(6) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(7) * 2u), pp_ld_u16((0x8011B59Cu + (u32)(7) * 2u)));
                            }
                        while (0);
                    }
                else
                    {
                        do
                            {
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(0) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(0) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(1) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(1) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(2) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(2) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(3) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(3) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(4) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(4) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(5) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(5) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(6) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(6) * 2u)));
                                pp_st_u16(((o + 320 /*.v*/) + (u32)(7) * 2u), pp_ld_u16((0x8011B58Cu + (u32)(7) * 2u)));
                            }
                        while (0);
                    }
            }
    }
}

PPRet pp_thunk_func_8008BEA4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008BEA4((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008BEA4 = { "func_8008BEA4", 0x8008BEA4u, "ii", 'v', 32, pp_thunk_func_8008BEA4, 'g' };
