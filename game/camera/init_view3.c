/*
 * init_view3 — starts the chase camera of a view.
 *
 * Sets the car's view and saved view bytes (+0x35D, +0x35E) to 2 and the rear
 * offsets 0x801526E0 and 0x801526F8 to 5 and 20 in demo mode (HUD flag 8),
 * otherwise to the track defaults.
 *
 * ROM: 0x800E9234 (148 bytes)
 */
#include "pp_rt.h"
#include <assert.h>
#include "native/types.h"
#include "native/nat.h"

void init_view3(CarData *gc);

/* init_view3 @ 0x800E9234 */
void init_view3(CarData *gc)
{
    s8 view;
    gc->saved_render_state = 2;
    view = gc->slot_35C;
    gc->render_state = gc->saved_render_state;
    assert(view >= 0 && view < 4);
    if (gstate & 8) {
        chase_cam[view].offset_dir_scale = 5.0f;
        chase_cam_801526F8[view].offset_axis_scale = 2.0e1f;
    } else {
        chase_cam[view].offset_dir_scale = 3.0f;
        chase_cam_801526F8[view].offset_axis_scale = 16.0f;
    }
    arr_80152574[view] = 1;
}

PPRet pp_thunk_init_view3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    init_view3((CarData *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_init_view3 = { "init_view3", 0x800E9234u, "i", 'v', 32, pp_thunk_init_view3, 'g' };
