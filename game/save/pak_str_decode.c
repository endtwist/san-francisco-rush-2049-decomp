/*
 * pak_str_decode — converts Controller Pak font codes to a string.
 *
 * Takes `len` pak codes from `in`, drops trailing codes 0 and 15, and
 * maps the rest through the table of 256 halfwords at 0x8011EAEC. If any
 * code is above 65 the output is the 0xFF marker followed by two bytes
 * (high, low) per character and two zero bytes; otherwise it is one byte
 * per character and a zero. Embedded 0 codes become 15 first. The codes
 * are staged in a 32-byte area of the ROM's 104-byte stack frame.
 *
 * ROM: 0x800A1644 (716 bytes)
 */
#include "pp_rt.h"

void pp_pak_str_decode(u32 out, u32 in, u8 len);

/* buf: ROM stack slot 32(sp) of the 104-byte frame */

void pp_pak_str_decode(u32 out, u32 in, u8 len)
{
    PP_FRAME(_fp, 104);
    u32 _fp_rom = _fp + 0;   /* the ROM's 104-byte frame */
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
