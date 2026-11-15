/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A1644
 *   ROM addr : 0x800A1644   size: 716 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A1644.c (byte-matched; lock src/blob/func_800A1644.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A1644.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A1644(u32 out, u32 in, u8 len);

/* NOTE: func_800A1644.buf: ROM stack slot 32(sp) of the 104-byte frame (data/romslots.txt, verified in retail code) */

/* func_800A1644 @ 0x800A1644: mechanically ported by port.py */
void pp_func_800A1644(u32 out, u32 in, u8 len)
{
    PP_FRAME(_fp, 104);
    u32 _fp_rom = _fp + 0;   /* the ROM's 104-byte frame (data/romslots.txt) */
    {
        s32 i;
        s32 wide;
        u32 dst;
        u32 src;
        (dst = (u32)(out));
        (src = (u32)(in));
        (wide = (s32)(0));
        for ((i = (s32)((((s32)(len)) - 1))); (i >= 0); (i--))
            {
                if (((((s32)(pp_ld_u8((src + (u32)(i) * 1u)))) != 0) && (((s32)(pp_ld_u8((src + (u32)(i) * 1u)))) != 15)))
                    {
                        break;
                    }
            }
        (len = (u8)(((u8)((i + 1)))));
        for (; (i >= 0); (i--))
            {
                if ((((s32)(pp_ld_u8((src + (u32)(i) * 1u)))) == 0))
                    {
                        pp_st_u8(((_fp_rom + 32) + (u32)(i) * 1u), ((u8)(15)));
                    }
                else
                    {
                        pp_st_u8(((_fp_rom + 32) + (u32)(i) * 1u), pp_ld_u8((src + (u32)(i) * 1u)));
                        if ((((s32)(pp_ld_u8(((_fp_rom + 32) + (u32)(i) * 1u)))) > 65))
                            {
                                (wide = (s32)(1));
                            }
                    }
            }
        if (wide)
            {
                pp_st_u8((dst++), ((u8)(255)));
                for ((i = (s32)(0)); (i < ((s32)(len))); (i++))
                    {
                        pp_st_u8((dst++), ((u8)((((s32)(pp_ld_u16((0x8011EAECu + (u32)(pp_ld_u8(((_fp_rom + 32) + (u32)(i) * 1u))) * 2u)))) >> 8))));
                        pp_st_u8((dst++), ((u8)((((s32)(pp_ld_u16((0x8011EAECu + (u32)(pp_ld_u8(((_fp_rom + 32) + (u32)(i) * 1u))) * 2u)))) & 255))));
                    }
                pp_st_u8((dst++), ((u8)(0)));
                pp_st_u8(dst, ((u8)(0)));
            }
        else
            {
                for ((i = (s32)(0)); (i < ((s32)(len))); (i++))
                    {
                        pp_st_u8((dst + (u32)(i) * 1u), ((u8)(pp_ld_u16((0x8011EAECu + (u32)(pp_ld_u8(((_fp_rom + 32) + (u32)(i) * 1u))) * 2u)))));
                    }
                pp_st_u8((dst + (u32)(i) * 1u), ((u8)(0)));
            }
    }
}

PPRet pp_thunk_func_800A1644(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A1644((u32)a[0].v.i, (u32)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A1644 = { "func_800A1644", 0x800A1644u, "iii", 'v', 32, pp_thunk_func_800A1644, 'g' };
