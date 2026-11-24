/*
 * ui_draw_flags_set — sets bits of the 2D draw flag word and emits the matching RDP modes.
 *
 * Sets the bits of mask in ui_draw_flags; bit 0x4000 also appends a combiner command and resets the cached draw mode, bit 1 appends an RDP mode
 * command, and bits 0x10 and 0x20 switch the draw mode through ui_draw_mode_set.
 *
 * ROM: 0x800878E0 (296 bytes)
 */
#include "native/types.h"
#include "native/nat_gfx2d.h"
#include "frontend/text_native.h"

void pp_ui_draw_flags_set(u32 mask)
{
    if ((ui_draw_flags & mask) != mask)
    {
        ui_draw_flags = ui_draw_flags | mask;
        if (mask & 16384)
        {
            gfx2d_emit(0xFCFFFFFFu, 0xFFFDF6FBu);
            if (ui.draw_mode <= 0 || ui.draw_mode >= 4)
            {
                gfx2d_emit(0xE3000A01u, 0x00000000u);
            }
            ui.draw_mode = -1;
        }
        if (mask & 1)
        {
            gfx2d_emit(0xE2001E01u, 0x00000001u);
        }
        if (mask & 16)
        {
            gfx2d_emit(0xE2001D00u, 0x00000004u);
            pp_ui_draw_mode_set(ui.draw_mode);
        }
        if (mask & 32)
        {
            pp_ui_draw_mode_set(ui.draw_mode);
        }
    }
}
