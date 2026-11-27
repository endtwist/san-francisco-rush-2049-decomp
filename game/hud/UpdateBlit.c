/*
 * UpdateBlit — copies a blit record into its draw slot.
 *
 * Applies the blit's fields to the slot ui_sprites[index]: image, position and size (via the slot setter), crop bounds, state, colour and mode, the
 * secondary flag, and the enabled bit, which is set when the blit's name is -1. Called after every change to a HUD blit. The slot index has no bound,
 * as in the original: a blit whose ZOID_AddBlit found no free slot (render_slot 0xFFFF) writes the 32 bytes past the table that its index names.
 *
 * ROM: 0x80094EC8 (192 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "input/blit_slot.h"

void blit_slot_crop_set(s32 slot, s32 arg1, s32 arg2, s32 arg3, s32 arg4);    /* input/blit_slot_crop_set.c */
void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode);            /* input/blit_slot_data_set.c */
void blit_slot_flip_flag_set(s32 slot, s32 flip);                             /* input/blit_slot_flip_flag_set.c */
void blit_slot_callback_flag_set(s32 slot, s32 enable);                       /* input/blit_slot_callback_flag_set.c */

/* Sets the model, texture (or draw function), image and the four halfwords of the draw slot of a blit, then its crop,
 * state, colour and mode, the flip flag and the callback flag (set when the name is NAT_PTR_NONE: the slot calls the blit's draw function). */
void pp_UpdateBlit(Blit *spr)
{
    input_buffer_t *r = blit_slot_buffer((s32)spr->render_slot);   /* 0xFFFF (no slot was free): the heap bytes past the table (input/blit_slot.h) */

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
