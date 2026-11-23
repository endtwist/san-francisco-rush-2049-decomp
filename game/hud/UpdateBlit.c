/*
 * UpdateBlit — copies a blit record into its draw slot.
 *
 * Applies the blit's fields to the slot at 0x80140BF0 + 32 * index: image, position and size (via the slot setter), crop bounds, state,
 * colour and mode, the secondary flag (byte +25), and the enabled bit, which is set when the blit's name is -1. Called after every change
 * to a HUD blit.
 *
 * ROM: 0x80094EC8 (192 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void blit_slot_crop_set(s32 slot, s32 arg1, s32 arg2, s32 arg3, s32 arg4);    /* input/blit_slot_crop_set.c */
void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode);            /* input/blit_slot_data_set.c */
void blit_slot_flip_flag_set(s32 slot, s32 flip);                             /* input/blit_slot_flip_flag_set.c */
void blit_slot_callback_flag_set(s32 slot, s32 enable);                       /* input/blit_slot_callback_flag_set.c */
#include "hud/blit_native.h"

void pp_UpdateBlit(Blit *spr);

/* Sets the model, texture (or draw function), image and the four halfwords of the draw slot of a blit (32-byte records at 0x80140BF0), then its crop,
 * state, colour and mode, the flip flag and the callback flag (set when the name is NAT_PTR_NONE: the slot calls the blit's draw function). */
void pp_UpdateBlit(Blit *spr)
{
    input_buffer_t *r = &NAT_AT(input_buffer, spr->render_slot);

    r->model = (u16)spr->tex_index;
    if (spr->name == NAT_PTR_NONE)
        r->draw = spr->draw;
    else
        r->tex = (NlTexture *)spr->info;
    r->pal = spr->image;
    r->x = spr->x;
    r->y = spr->y;
    r->w = spr->width;
    r->h = spr->height;
    blit_slot_crop_set((s32)spr->render_slot, (s32)spr->top, (s32)spr->bot, (s32)spr->left, (s32)spr->right);
    blit_slot_data_set((s32)spr->render_slot, (s32)spr->hide, (s32)spr->alpha, spr->state);
    blit_slot_flip_flag_set((s32)spr->render_slot, (s32)spr->flip);
    blit_slot_callback_flag_set((s32)spr->render_slot, spr->name == NAT_PTR_NONE);
}

PPRet pp_thunk_UpdateBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_UpdateBlit((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_UpdateBlit = { "UpdateBlit", 0x80094EC8u, "i", 'v', 32, pp_thunk_UpdateBlit, 'g' };
