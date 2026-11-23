/*
 * ui_dl_begin — starts the 2D display list of a frame.
 *
 * When no list is open (0x80149438 is 0) it resets the 2D state (draw flags 0x8012E608, clip rectangle to the screen size from 0x8002AFC0 / 0x8002AFC4,
 * depth, colour), flips the list buffer index 0x8012E6C0 between 0 and 1, points the write cursor 0x80149438 at that buffer (0x80124FE8 + 19200 * index)
 * and writes the opening RDP words (pipe sync, texture settings).
 *
 * ROM: 0x800A4934 (400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gfx2d.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_ui_dl_begin(void);

void pp_ui_dl_begin(void)
{
    if (gfx2p != NULL)
        return;
    ui_draw_flags = 0;
    ui_clip_x0 = 0;
    ui_clip_y0 = 0;
    ui_clip_x1 = video.width - 1;
    ui_clip_y1 = video.height - 1;
    ui_prim_depth = 0;
    ui_fill_alpha.fill_alpha = 255;
    ui_loaded_image = 0;
    ui_loaded_tile = 0;
    ui_dl_index++;
    if (ui_dl_index >= 2)
        ui_dl_index = 0;
    gfx2p = gfx2d_buffer(ui_dl_index);
    ui.draw_mode = -1;
    ui_textlut_state = -1;
    ui_palette_img = NULL;
    gfx2d_emit(0xF9000000u, 0x00000010u);       /* gDPSetBlendColor */
    gfx2d_emit(0xE7000000u, 0x00000000u);       /* gDPPipeSync */
    gfx2d_emit(0xE3000C00u, 0x00000000u);
    gfx2d_emit(0xD9000000u, 0x00000000u);
    pp_ui_draw_mode_set(1);
    if (video.height >= 221)
        pp_ui_draw_flags_set(32768);
}

PPRet pp_thunk_ui_dl_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_dl_begin();
    return r;
}
const PPPortInfo pp_info_ui_dl_begin = { "ui_dl_begin", 0x800A4934u, "", 'v', 32, pp_thunk_ui_dl_begin, 'g' };
