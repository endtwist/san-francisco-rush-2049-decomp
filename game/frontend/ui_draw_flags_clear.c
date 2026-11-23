/*
 * ui_draw_flags_clear — clears bits of the 2D draw flag word and emits the matching RDP modes.
 *
 * Clears the bits of mask in 0x8012E608; clearing bit 1 appends an RDP mode command and the 0x10 and 0x20 bits go through ui_draw_mode_set.
 *
 * ROM: 0x8008705C (180 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gfx2d.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_ui_draw_flags_clear(u32 mask);

void pp_ui_draw_flags_clear(u32 mask)
{
    if (ui_draw_flags & mask)
    {
        ui_draw_flags = ui_draw_flags & ~mask;
        if (mask & 1)
        {
            gfx2d_emit(0xE2001E01u, 0x00000000u);
        }
        if (mask & 16)
        {
            gfx2d_emit(0xE2001D00u, 0x00000000u);
            pp_ui_draw_mode_set(ui.draw_mode);
        }
        if (mask & 32)
        {
            pp_ui_draw_mode_set(ui.draw_mode);
        }
    }
}
