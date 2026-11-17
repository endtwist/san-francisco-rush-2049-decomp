/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_str_decode
 *   ROM addr : 0x800A1644   size: 716 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A1644.c (byte-matched; lock src/blob/func_800A1644.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_str_decode.c (see docs/058). */
#include "pp_rt.h"

void pp_pak_str_decode(u32 out, u32 in, u8 len);

/* NOTE: pak_str_decode.buf: ROM stack slot 32(sp) of the 104-byte frame (data/romslots.txt, verified in retail code) */

/* pak_str_decode @ 0x800A1644: mechanically ported by port.py */
void pp_pak_str_decode(u32 out, u32 in, u8 len)
{
    PP_FRAME(_fp, 104);
    u32 _fp_rom = _fp + 0;   /* the ROM's 104-byte frame (data/romslots.txt) */
    {
        s32 i;
        s32 wide;
        u32 dst;
        u32 src;
        dst = out;
        src = in;
        wide = 0;
        for (i = len - 1; i >= 0; i--)
            {
                if (pp_ld_u8(src + (u32)i * 1u) != 0 && pp_ld_u8(src + (u32)i * 1u) != 15)
                    {
                        break;
                    }
            }
        len = (u8)(i + 1);
        for (; i >= 0; i--)
            {
                if (pp_ld_u8(src + (u32)i * 1u) == 0)
                    {
                        pp_st_u8(_fp_rom + 32 + (u32)i * 1u, 15);
                    }
                else
                    {
                        pp_st_u8(_fp_rom + 32 + (u32)i * 1u, pp_ld_u8(src + (u32)i * 1u));
                        if (pp_ld_u8(_fp_rom + 32 + (u32)i * 1u) > 65)
                            {
                                wide = 1;
                            }
                    }
            }
        if (wide)
            {
                pp_st_u8(dst++, 255);
                for (i = 0; i < len; i++)
                    {
                        pp_st_u8(dst++, (u8)(pp_ld_u16(0x8011EAECu + pp_ld_u8(_fp_rom + 32 + (u32)i * 1u) * 2u) >> 8));
                        pp_st_u8(dst++, (u8)(pp_ld_u16(0x8011EAECu + pp_ld_u8(_fp_rom + 32 + (u32)i * 1u) * 2u) & 255));
                    }
                pp_st_u8(dst++, 0);
                pp_st_u8(dst, 0);
            }
        else
            {
                for (i = 0; i < len; i++)
                    {
                        pp_st_u8(dst + (u32)i * 1u, (u8)pp_ld_u16(0x8011EAECu + pp_ld_u8(_fp_rom + 32 + (u32)i * 1u) * 2u));
                    }
                pp_st_u8(dst + (u32)i * 1u, 0);
            }
    }
}

PPRet pp_thunk_pak_str_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_str_decode(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_str_decode = { "pak_str_decode", 0x800A1644u, "iii", 'v', 32, pp_thunk_pak_str_decode, 'g' };
