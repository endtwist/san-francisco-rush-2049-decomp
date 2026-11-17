/*
 * dl_image_addrs_rebase — adds a base offset to addresses inside a display list.
 *
 * Walks the 8-byte commands from start to end. For commands whose opcode is
 * not in the skipped ranges, an opcode 0xFD (G_SETTIMG) and an opcode 0xE1
 * followed by opcode 4 get base added to the low 24 bits of their second word;
 * the top 4 bits are kept.
 *
 * ROM: 0x80096A00 (256 bytes)
 */
#include "pp_rt.h"

void pp_dl_image_addrs_rebase(u32 start, u32 end, s32 base);

/* dl_image_addrs_rebase @ 0x80096A00 */
void pp_dl_image_addrs_rebase(u32 start, u32 end, s32 base)
{
    {
        u32 gfx;
        u8 cmd;
        u8 next;
        u32 val;
        s32 off;
        for (gfx = start; gfx < end; ({ u32 _o = gfx; gfx += 8u; _o; }))
            {
                cmd = (u8)((pp_ld_u32(gfx + 0 /*Gfx.w0*/) & 4278190080u) >> 24);
                if ((cmd & 192) != 64 && (cmd & 192) != 128 && (cmd < 9 || cmd >= 64) && (cmd < 192 || cmd >= 214))
                    {
                        next = (u8)((pp_ld_u32(gfx + 1 * 8u + 0 /*Gfx.w0*/) & 4278190080u) >> 24);
                        if (cmd == 253)
                            {
                                off = base;
                                val = (pp_ld_u32(gfx + 4 /*Gfx.w1*/) & 251658240) | ((pp_ld_u32(gfx + 4 /*Gfx.w1*/) + (u32)off) & 16777215);
                                pp_st_u32(gfx + 4 /*Gfx.w1*/, val);
                            }
                        if (cmd == 225 && next == 4)
                            {
                                off = base;
                                val = (pp_ld_u32(gfx + 4 /*Gfx.w1*/) & 251658240) | ((pp_ld_u32(gfx + 4 /*Gfx.w1*/) + (u32)off) & 16777215);
                                pp_st_u32(gfx + 4 /*Gfx.w1*/, val);
                            }
                    }
            }
    }
}

PPRet pp_thunk_dl_image_addrs_rebase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dl_image_addrs_rebase(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_dl_image_addrs_rebase = { "dl_image_addrs_rebase", 0x80096A00u, "iii", 'v', 32, pp_thunk_dl_image_addrs_rebase, 'g' };
