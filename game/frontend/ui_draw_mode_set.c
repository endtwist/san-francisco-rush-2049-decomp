/*
 * ui_draw_mode_set — emits the RDP modes for a 2D draw mode.
 *
 * Modes 0 to 4 each append the cycle type, render mode and combiner commands for that kind of 2D drawing (filled rectangles, textured, alpha); the current mode is cached
 * in 0x8014A248 so a repeated mode emits nothing. The 2D flag bits 0x10 and 0x20 of 0x8012E608 modify the output.
 *
 * ROM: 0x80086A50 (1548 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gfx2d.h"

void pp_ui_draw_mode_set(s32 mode);

void pp_ui_draw_mode_set(s32 mode)
{
    switch (mode)
    {
        case 0:
            if (ui.draw_mode != 0)
            {
                gfx2d_emit(0xE3000A01u, 0x00200000u);
            }
            gfx2d_emit(0xE200001Cu, 0x0F0A4000u);
            gfx2d_emit(0xFCFFFFFFu, 0xFFFCF279u);
            break;
        case 1:
            if (ui.draw_mode <= 0 || ui.draw_mode >= 4)
            {
                gfx2d_emit(0xE3000A01u, 0x00000000u);
            }
            if ((ui_draw_flags & 16) && (ui_draw_flags & 32))
            {
                gfx2d_emit(0xE200001Cu, 0x00504A70u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 32)
            {
                gfx2d_emit(0xE200001Cu, 0x00504240u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 16)
            {
                gfx2d_emit(0xE200001Cu, 0x00504A70u);
                gfx2d_emit(0xFCFFFFFFu, 0xFFFCF279u);
            }
            else
            {
                gfx2d_emit(0xE200001Cu, 0x00504240u);
                gfx2d_emit(0xFCFFFFFFu, 0xFFFCF279u);
            }
            break;
        case 2:
            if (ui.draw_mode <= 0 || ui.draw_mode >= 4)
            {
                gfx2d_emit(0xE3000A01u, 0x00000000u);
            }
            if ((ui_draw_flags & 16) && (ui_draw_flags & 32))
            {
                gfx2d_emit(0xE200001Cu, 0x00504A70u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 32)
            {
                gfx2d_emit(0xE200001Cu, 0x00504240u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 16)
            {
                gfx2d_emit(0xE200001Cu, 0x00504A70u);
                gfx2d_emit(0xFC11FE23u, 0xFFFFF3F9u);
            }
            else
            {
                gfx2d_emit(0xE200001Cu, 0x00504240u);
                gfx2d_emit(0xFC11FE23u, 0xFFFFF3F9u);
            }
            break;
        case 3:
            if (ui.draw_mode <= 0 || ui.draw_mode >= 4)
            {
                gfx2d_emit(0xE3000A01u, 0x00000000u);
            }
            if ((ui_draw_flags & 16) && (ui_draw_flags & 32))
            {
                gfx2d_emit(0xE200001Cu, 0x00553078u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 32)
            {
                gfx2d_emit(0xE200001Cu, 0x0F0A7008u);
                gfx2d_emit(0xFC119623u, 0xFF2FFFFFu);
            }
            else
            if (ui_draw_flags & 16)
            {
                gfx2d_emit(0xE200001Cu, 0x00553078u);
                gfx2d_emit(0xFC11FE23u, 0xFFFFF3F9u);
            }
            else
            {
                gfx2d_emit(0xE200001Cu, 0x0F0A7008u);
                gfx2d_emit(0xFC11FE23u, 0xFFFFF3F9u);
            }
            break;
        case 4:
            if (ui.draw_mode < 4)
            {
                gfx2d_emit(0xE3000A01u, 0x00100000u);
            }
            gfx2d_emit(0xE200001Cu, 0x00504240u);
            gfx2d_emit(0xFCFFABFFu, 0xFFFC9238u);
            gfx2d_emit(0xFB000000u, 0x00000055u);
            break;
    }
    ui.draw_mode = mode;
}

PPRet pp_thunk_ui_draw_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_draw_mode_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_draw_mode_set = { "ui_draw_mode_set", 0x80086A50u, "i", 'v', 32, pp_thunk_ui_draw_mode_set, 'g' };
