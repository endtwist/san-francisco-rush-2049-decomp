/*
 * tex_image_load_emit — emits the RDP commands that load a texture into texture memory.
 *
 * Arguments are the image address, texture type, texel size, width, height, the
 * source rectangle (uls, ult, lrs, lrt), the palette and a tile selector. For
 * tile 0 the image pointer is moved down to row ult (by texel size) and the
 * height becomes lrt - ult + 1. Depending on the type and the renderer mode bits
 * of the render state it writes a sequence of 8-byte display list commands at the
 * display list write pointer: G_SETTIMG (0xFD), G_SETTILE (0xF5), G_LOADSYNC
 * (0xE6), G_LOADTILE (0xF4) or G_LOADBLOCK variants and G_SETTILE for the
 * render tile, with mask and shift values from tex_dim_log2. The first mode
 * decision is kept in a stack slot of the ROM's 632-byte frame, which the
 * port reproduces.
 *
 * ROM: 0x80087A08 (10048 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_gfx2d.h"
void pp_ui_draw_flags_set(u32 mask);
void pp_ui_draw_mode_set(s32 mode);
s32 pp_tex_dim_log2(s32 arg0);

void pp_tex_image_load_emit(const u8 *image, u16 type, u16 siz, u16 width, u16 height, u16 uls, u16 ult, u16 lrs, u16 lrt, u16 pal, s32 tile);

/* the ROM keeps the draw mode it decided on in a stack slot of its 632-byte frame (data/romslots.txt, 628(sp)): here it is a local */
void pp_tex_image_load_emit(const u8 *image, u16 type, u16 siz, u16 width, u16 height, u16 uls, u16 ult, u16 lrs, u16 lrt, u16 pal, s32 tile)
{
    s32 mode = ui.draw_mode;               /* a type that sets no mode keeps the current one (the ROM read a stale stack slot here) */
    u32 img = nat_map_n64(image);          /* the image's address as the RDP commands carry it: it is offset to the row ult and stored, never read */
    u16 masks;
    u16 maskt;

    if (tile == 0)
    {
        if (siz == 3)
        {
            img = img + (u32)(ult * width) * 4u;
        }
        else
        if (siz == 2)
        {
            img = img + (u32)(ult * width) * 2u;
        }
        else
        if (siz == 1)
        {
            img = img + (u32)(ult * width) * 1u;
        }
        else
        {
            img = img + (u32)pp_div_s32(ult * width, 2) * 1u;
        }
        height = (u16)(lrt - ult + 1);
    }
    else
    {
        tile = (s32)(((s64)uls << 48) + ((s64)ult << 32) + ((s64)lrs << 16) + lrt);
    }
    if (type == 0 || type == 2)
    {
        if ((ui_draw_flags & 32) || (ui_draw_flags & 16) || (ui_draw_flags & 32768))
        {
            mode = 1;
        }
        else
        {
            mode = 0;
        }
    }
    else
    if (type == 5)
    {
        mode = 4;
    }
    else
    if (type == 4 || type == 3)
    {
        if (ui_draw_flags & 1)
        {
            mode = 3;
        }
        else
        {
            mode = 2;
        }
    }
    if (type == 3)
    {
        pp_ui_draw_flags_set(32);
    }
    if (mode != ui.draw_mode)
    {
        pp_ui_draw_mode_set(mode);
    }
    if (img == ui_loaded_image && ui_loaded_tile == tile)
    {
        return;
    }
    if (tile != 0)
    {
        masks = (u16)pp_tex_dim_log2(uls - lrs);
        maskt = (u16)pp_tex_dim_log2(ult - lrt);
    }
    else
    {
        masks = (u16)pp_tex_dim_log2((s32)width);
        maskt = (u16)pp_tex_dim_log2((s32)height);
    }
    if (type == 0)
    {
        if (ui_textlut_state != 0)
        {
            gfx2d_emit(0xE3001001u, 0x00000000u);
            ui_textlut_state = 0;
        }
        if (siz == 2)
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD100000u, img);
                    gfx2d_emit(0xF5100000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 0) >> 0) - 1 < 2047 ? ((width * height + 0) >> 0) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 2, 8) ? 1 : pp_div_s32(width * 2, 8)) - 1, 1 > pp_div_s32(width * 2, 8) ? 1 : pp_div_s32(width * 2, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)((width * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
        else
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((3 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((3 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((3 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD180000u, img);
                    gfx2d_emit(0xF5180000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 0) >> 0) - 1 < 2047 ? ((width * height + 0) >> 0) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 4, 8) ? 1 : pp_div_s32(width * 4, 8)) - 1, 1 > pp_div_s32(width * 4, 8) ? 1 : pp_div_s32(width * 4, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((0 & 0x7u) << 21) | ((3 & 0x3u) << 19) | (((u32)((width * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
    }
    else
    if (type == 2 || type == 5)
    {
        if (ui_textlut_state != 1)
        {
            gfx2d_emit(0xE3001001u, 0x00008000u);
            ui_textlut_state = 1;
        }
        if (siz == 1)
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD500000u, img);
                    gfx2d_emit(0xF5500000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 1) >> 1) - 1 < 2047 ? ((width * height + 1) >> 1) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) - 1, 1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
            if (type == 5)
            {
                gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)((width + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((1 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | (((u32)(masks + 1) & 0xFu) << 4) | ((15 & 0xFu) << 0));
                gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((1 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
            }
        }
        else
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width >> 1) - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD500000u, img);
                    gfx2d_emit(0xF5500000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 3) >> 2) - 1 < 2047 ? ((width * height + 3) >> 2) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) - 1, 1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((2 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)(((width >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
    }
    else
    if (type == 4)
    {
        if (ui_textlut_state != 0)
        {
            gfx2d_emit(0xE3001001u, 0x00000000u);
            ui_textlut_state = 0;
        }
        if (siz == 1)
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD900000u, img);
                    gfx2d_emit(0xF5900000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 1) >> 1) - 1 < 2047 ? ((width * height + 1) >> 1) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) - 1, 1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
        else
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width >> 1) - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD900000u, img);
                    gfx2d_emit(0xF5900000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 3) >> 2) - 1 < 2047 ? ((width * height + 3) >> 2) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) - 1, 1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((4 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)(((width >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
    }
    else
    if (type == 3)
    {
        if (ui_textlut_state != 0)
        {
            gfx2d_emit(0xE3001001u, 0x00000000u);
            ui_textlut_state = 0;
        }
        if (siz == 2)
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD700000u, img);
                    gfx2d_emit(0xF5700000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 0) >> 0) - 1 < 2047 ? ((width * height + 0) >> 0) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 2, 8) ? 1 : pp_div_s32(width * 2, 8)) - 1, 1 > pp_div_s32(width * 2, 8) ? 1 : pp_div_s32(width * 2, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((2 & 0x3u) << 19) | (((u32)((width * 2 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
        else
        if (siz == 1)
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(width - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)(((lrs - uls + 1) * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD700000u, img);
                    gfx2d_emit(0xF5700000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 1) >> 1) - 1 < 2047 ? ((width * height + 1) >> 1) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) - 1, 1 > pp_div_s32(width * 1, 8) ? 1 : pp_div_s32(width * 1, 8)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width * 1 + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
        else
        {
            if (tile != 0)
            {
                {
                    gfx2d_emit(((253 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((width >> 1) - 1) & 0xFFFu) << 0), img);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((1 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(((244 & 0xFFu) << 24) | (((u32)(uls << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((7 & 0x7u) << 24) | (((u32)(lrs << ((2 - 1) & 31)) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)(lrs << 2) & 0xFFFu) << 12) | (((u32)(lrt << 2) & 0xFFFu) << 0));
                }
                ;
            }
            else
            {
                {
                    gfx2d_emit(0xFD700000u, img);
                    gfx2d_emit(0xF5700000u, ((7 & 0x7u) << 24) | ((0 & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(0xE6000000u, 0x00000000u);
                    gfx2d_emit(0xF3000000u, ((7 & 0x7u) << 24) | (((u32)(((width * height + 3) >> 2) - 1 < 2047 ? ((width * height + 3) >> 2) - 1 : 2047) & 0xFFFu) << 12) | (((u32)pp_div_s32((1 << 11) + (1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) - 1, 1 > pp_div_s32(width, 16) ? 1 : pp_div_s32(width, 16)) & 0xFFFu) << 0));
                    gfx2d_emit(0xE7000000u, 0x00000000u);
                    gfx2d_emit(((245 & 0xFFu) << 24) | ((3 & 0x7u) << 21) | ((0 & 0x3u) << 19) | (((u32)(((width >> 1) + 7) >> 3) & 0x1FFu) << 9) | ((0 & 0x1FFu) << 0), ((0 & 0x7u) << 24) | ((pal & 0xFu) << 20) | ((2 & 0x3u) << 18) | ((maskt & 0xFu) << 14) | ((0 & 0xFu) << 10) | ((2 & 0x3u) << 8) | ((masks & 0xFu) << 4) | ((0 & 0xFu) << 0));
                    gfx2d_emit(((242 & 0xFFu) << 24) | (((u32)(uls << 2) & 0xFFFu) << 12) | (((u32)(ult << 2) & 0xFFFu) << 0), ((0 & 0x7u) << 24) | (((u32)((uls + width - 1) << 2) & 0xFFFu) << 12) | (((u32)((ult + height - 1) << 2) & 0xFFFu) << 0));
                }
                ;
            }
        }
    }
    ui_loaded_image = img;
    ui_loaded_tile = tile;
}

PPRet pp_thunk_tex_image_load_emit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_image_load_emit((const u8 *)nat_ptr(a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i, (u16)a[3].v.i, (u16)a[4].v.i, (u16)a[5].v.i, (u16)a[6].v.i, (u16)a[7].v.i, (u16)a[8].v.i, (u16)a[9].v.i, (s32)a[10].v.i);
    return r;
}
const PPPortInfo pp_info_tex_image_load_emit = { "tex_image_load_emit", 0x80087A08u, "iiiiiiiiiii", 'v', 32, pp_thunk_tex_image_load_emit, 'g' };
