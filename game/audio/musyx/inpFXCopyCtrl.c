/*
 * inpFXCopyCtrl — MusyX input layer: copies one controller between two
 * voices.
 *
 * Copies controller `controller` in the per-voice FX controller table
 * (134-byte rows at 0x80055000, selected by the low byte of each voice's
 * identifier at offset 96) from `source` to `destination`. A 14-bit
 * controller (below 64, or 128/129, 132/133) copies both bytes of its pair;
 * any other copies one byte.
 *
 * ROM: 0x80020DA8 (420 bytes)
 */
#include "pp_rt.h"

void pp_inpFXCopyCtrl(u8 controller, u32 destination, u32 source);

void pp_inpFXCopyCtrl(u8 controller, u32 destination, u32 source)
{
    {
        u32 dst;
        u32 src;
        u32 index;
        u32 dstdata;
        u32 srcdata;
        dst = pp_ld_u32(destination + 96 /*VoicePrefix.identifier60*/) & 255;
        src = pp_ld_u32(source + 96 /*VoicePrefix.identifier60*/) & 255;
        if (controller < 64)
            {
                index = (u32)(controller & 31);
                dstdata = 0x80055000u + dst * 134u + index * 1u;
                srcdata = 0x80055000u + src * 134u + index * 1u;
                pp_st_u8(dstdata + 0 * 1u, pp_ld_u8(srcdata + 0 * 1u));
                pp_st_u8(dstdata + 32 * 1u, pp_ld_u8(srcdata + 32 * 1u));
            }
        else
            if (controller == 128 || controller == 129)
                {
                    index = (u32)(controller & 254);
                    dstdata = 0x80055000u + dst * 134u + index * 1u;
                    srcdata = 0x80055000u + src * 134u + index * 1u;
                    pp_st_u8(dstdata + 0 * 1u, pp_ld_u8(srcdata + 0 * 1u));
                    pp_st_u8(dstdata + 1 * 1u, pp_ld_u8(srcdata + 1 * 1u));
                }
            else
                if (controller == 132 || controller == 133)
                    {
                        index = (u32)(controller & 254);
                        dstdata = 0x80055000u + dst * 134u + index * 1u;
                        srcdata = 0x80055000u + src * 134u + index * 1u;
                        pp_st_u8(dstdata + 0 * 1u, pp_ld_u8(srcdata + 0 * 1u));
                        pp_st_u8(dstdata + 1 * 1u, pp_ld_u8(srcdata + 1 * 1u));
                    }
                else
                    {
                        pp_st_u8(0x80055000u + dst * 134u + controller * 1u, pp_ld_u8(0x80055000u + src * 134u + controller * 1u));
                    }
    }
}

PPRet pp_thunk_inpFXCopyCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpFXCopyCtrl((u8)a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpFXCopyCtrl = { "inpFXCopyCtrl", 0x80020DA8u, "iii", 'v', 32, pp_thunk_inpFXCopyCtrl, 'g' };
