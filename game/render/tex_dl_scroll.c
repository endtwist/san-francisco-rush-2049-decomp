/*
 * tex_dl_scroll — rewrites the tile sizes of a texture display list to scroll it.
 *
 * Rewrites the G_SETTILESIZE (0xF2) commands of a display list to scroll a
 * texture, up to the G_ENDDL. `x` and `y` replace the upper-left coordinates
 * (first word, bits 12-23 and 0-11), `right` and `bottom` the lower-right ones
 * (second word); a negative argument leaves that field alone. For each later
 * tile whose size is smaller than the first one's, x and y are halved to match
 * (the smaller levels of a mipmapped texture).
 *
 * ROM: 0x800BD104 (452 bytes)
 */
#include "pp_rt.h"

void pp_tex_dl_scroll(u32 commands, s32 x, s32 y, s32 right, s32 bottom);

void pp_tex_dl_scroll(u32 commands, s32 x, s32 y, s32 right, s32 bottom)
{
    {
        s32 width = -1;
        s32 height = -1;
        s32 size;
        u8 opcode;
        for (; ; ({ u32 _o = commands; commands += 8u; _o; }))
            {
                opcode = (u8)((pp_ld_u32(commands + 0 /*Command.first*/) & 4278190080u) >> 24);
                if ((opcode & 192) == 64 || (opcode & 192) == 128 || (opcode >= 9 && opcode < 64) || (opcode >= 192 && opcode < 214))
                    continue;
                if (opcode == 242)
                    {
                        if (x >= 0)
                            {
                                size = (s32)(((pp_ld_u32(commands + 4 /*Command.second*/) & 16773120) >> 12) + 4);
                                if (width < 0)
                                    width = size;
                                else
                                    while (size < width)
                                        {
                                            width = width >> 1;
                                            x = x >> 1;
                                        }
                                pp_st_u32(commands + 0 /*Command.first*/, (pp_ld_u32(commands + 0 /*Command.first*/) & 4278194175u) | (u32)(x << 12));
                            }
                        if (y >= 0)
                            {
                                size = (s32)((pp_ld_u32(commands + 4 /*Command.second*/) & 4095) + 4);
                                if (height < 0)
                                    height = size;
                                else
                                    while (size < height)
                                        {
                                            height = height >> 1;
                                            y = y >> 1;
                                        }
                                pp_st_u32(commands + 0 /*Command.first*/, (pp_ld_u32(commands + 0 /*Command.first*/) & 4294963200u) | (u32)y);
                            }
                        if (right >= 0)
                            pp_st_u32(commands + 4 /*Command.second*/, (pp_ld_u32(commands + 4 /*Command.second*/) & 4278194175u) | (u32)(right << 12));
                        if (bottom >= 0)
                            pp_st_u32(commands + 4 /*Command.second*/, (pp_ld_u32(commands + 4 /*Command.second*/) & 4294963200u) | (u32)bottom);
                    }
                else
                    if (opcode == 223)
                        break;
            }
    }
}

PPRet pp_thunk_tex_dl_scroll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_dl_scroll(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_scroll = { "tex_dl_scroll", 0x800BD104u, "iiiii", 'v', 32, pp_thunk_tex_dl_scroll, 'g' };
