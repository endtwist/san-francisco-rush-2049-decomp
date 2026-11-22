/*
 * screen_dim_curve_set — sets the screen dimming level through a lookup curve.
 *
 * Sets the screen dimming level through a lookup curve. The curve is a table
 * of (x, y) float pairs at 0x80114750, ended by an x of 32000 or more. The input
 * is interpolated linearly between the two pairs around it (left unchanged if
 * it is at or below the first x) and the result is stored at 0x80114744. A
 * result above zero sets bit 0x10 of the render flags 0x80149B88 and passes the
 * level, as a u16, to 0x8008A644; otherwise the bit is cleared.
 *
 * ROM: 0x800F6928 (400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_ui_prim_depth_set(u16 depth);
#undef screen_dim_curve_set   /* rom_calls.h names the registry call; this file defines the function */

void screen_dim_curve_set(f32 value);

/* Sets the screen dimming from a piecewise-linear curve (x, y points of arr_80114750, the last point has x >= 32000): `value` is mapped
 * through the curve, stored as the dim depth and, when positive, turns on text.flags bit 0x10 and sets the primitive depth. */
void screen_dim_curve_set(f32 value)
{
    s32 i = 0;

    while (value > NAT_AT(arr_80114750, i).x && NAT_AT(arr_80114750, i).x < 3.2e4f)
        i++;
    if (i > 0) {
        const arr_80114750_t *hi = &NAT_AT(arr_80114750, i);
        const arr_80114750_t *lo = &NAT_AT(arr_80114750, i - 1);
        f32 span = hi->x - lo->x;
        f32 rise = hi->y - lo->y;
        f32 into = value - lo->x;

        value = (into * rise) / span;
        value = value + lo->y;
    }
    unk_80114744.unk_0 = value;
    if (value > 0.0f) {
        text.flags |= 16;
        pp_ui_prim_depth_set(pp_f2i_u16(value));
    } else {
        text.flags &= ~16u;
    }
}

PPRet pp_thunk_screen_dim_curve_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    screen_dim_curve_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_screen_dim_curve_set = { "screen_dim_curve_set", 0x800F6928u, "f", 'v', 32, pp_thunk_screen_dim_curve_set, 'g' };
