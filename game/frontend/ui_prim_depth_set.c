/*
 * ui_prim_depth_set — emits the primitive depth command when the depth changes.
 *
 * If depth differs from the stored depth (s16 0x8012E67A) it appends a primitive-depth RDP command with depth to the display list and stores the value.
 * It then sets the draw flag 0x10 through ui_draw_flags_set in every case.
 *
 * ROM: 0x8008A644 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gfx2d.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_ui_prim_depth_set(u16 depth);

void pp_ui_prim_depth_set(u16 depth)
{
    if ((u16)ui_prim_depth != depth) {
        gfx2d_emit(0xEE000000u, (u32)depth << 16);        /* gDPSetPrimDepth(depth, 0) */
        ui_prim_depth = (s16)depth;
    }
    pp_ui_draw_flags_set(16);
}

PPRet pp_thunk_ui_prim_depth_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_prim_depth_set((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_prim_depth_set = { "ui_prim_depth_set", 0x8008A644u, "i", 'v', 32, pp_thunk_ui_prim_depth_set, 'g' };
