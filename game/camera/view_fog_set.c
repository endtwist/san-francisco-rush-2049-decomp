/*
 * view_fog_set — sets a view's fog settings.
 *
 * Sets the fog range and RGBA of view descriptor 0x8017A510 + i * 72 and packs
 * the colour as an RGBA5551 fill word.
 *
 * ROM: 0x800A7480 (136 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view);

/* view_fog_set @ 0x800A7480 */
void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view)
{
    s32 color;
    arr_8017A510_t *v = &arr_8017A510[NAT_IDX(view, 4)];
    v->near_clip = (u16)near_clip;
    v->far_clip = (u16)far_clip;
    v->red = (u8)red;
    v->green = (u8)green;
    v->blue = blue;
    v->alpha = alpha;
    color = (((red << 8) & 63488) | ((green * 8) & 1984) | ((blue >> 2) & 62) | 1) & 65535;
    gfx_80124FC8.fill_color_word = (u32)((color << 16) | color);
}

PPRet pp_thunk_view_fog_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    view_fog_set((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_view_fog_set = { "view_fog_set", 0x800A7480u, "iiiiiii", 'v', 32, pp_thunk_view_fog_set, 'g' };
