/*
 * ZOID_AddBlit — finds a free draw slot and fills it.
 *
 * Searches the slot table (input_buffer / ui_sprites, 32 bytes each, count ui_sprite_list.sprite_count) for the first slot whose state is 2
 * (free); returns -1 when the index reaches 200. Otherwise it writes the arguments (image, texture, resource ids, width and height) into
 * the slot, sets colour 255, the bounds to the full size, clears state and flags, raises the count and the high-water mark
 * (ui_sprite_peak) when needed, and returns the slot index.
 *
 * ROM: 0x800A79F4 (240 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

s32 ZOID_AddBlit(s16 model, NlTexture *tex, void *pal, s16 x, s32 y, s32 w, s32 h);

s32 ZOID_AddBlit(s16 model, NlTexture *tex, void *pal, s16 x, s32 y, s32 w, s32 h)
{
    s32 count = ui_sprite_list.sprite_count;
    s32 slot;

    for (slot = 0; slot < count; slot++) {
        if (ui_sprites[nat_idx(slot, 203)].hidden == 2)
            break;
    }
    if (slot >= 200)
        return -1;
    if (slot >= count) {
        count = count + 1;
        ui_sprite_list.sprite_count = count;
    }
    if (ui_sprite_peak < count)
        ui_sprite_peak = count;
    input_buffer[slot].model = (u16)model;
    input_buffer[slot].tex = tex;
    input_buffer[slot].pal = pal;
    input_buffer[slot].x = x;
    input_buffer[slot].mode = 0;
    input_buffer[slot].color = 255;
    input_buffer[slot].t0 = 0;
    input_buffer[slot].s0 = 0;
    input_buffer[slot].t1 = (s16)(h - 1);
    input_buffer[slot].s1 = (s16)(w - 1);
    ui_sprites[slot].hidden = 0;
    ui_sprites[slot].flags = 0;
    input_buffer[slot].w = (s16)w;
    input_buffer[slot].h = (s16)h;
    input_buffer[slot].y = (s16)y;
    return slot;
}

PPRet pp_thunk_ZOID_AddBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)ZOID_AddBlit((s16)a[0].v.i, (NlTexture *)nat_ptr(a[1].v.i), nat_ptr(a[2].v.i), (s16)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_ZOID_AddBlit = { "ZOID_AddBlit", 0x800A79F4u, "iiiiiii", 'i', 32, pp_thunk_ZOID_AddBlit, 'g' };
