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
#include "rom_calls.h"

#undef blit_slot_crop_set /* the converted functions are called directly */
#undef blit_slot_data_set
#undef blit_slot_flip_flag_set
#undef blit_slot_callback_flag_set

void blit_slot_crop_set(s32 slot, s32 arg1, s32 arg2, s32 arg3, s32 arg4);    /* input/blit_slot_crop_set.c */
void blit_slot_data_set(s32 slot, s32 state, s32 color, u16 mode);            /* input/blit_slot_data_set.c */
void blit_slot_flip_flag_set(s32 slot, s32 flip);                             /* input/blit_slot_flip_flag_set.c */
void blit_slot_callback_flag_set(s32 slot, s32 enable);                       /* input/blit_slot_callback_flag_set.c */
#include "hud/blit_native.h"

static void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12);
void pp_UpdateBlit(Blit *spr);

/* sets the texture, palette, model and the four halfwords of draw slot `index` (32-byte records at 0x80140BF0) */
static void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12)
{
    input_buffer_t *r = &NAT_AT(input_buffer, index);

    r->tex = w4;
    r->pal = w0;
    r->model = (u16)h8;
    r->x = (s16)hA;
    r->y = (s16)hC;
    r->w = (s16)h10;
    r->h = (s16)h12;
}

void pp_UpdateBlit(Blit *spr)
{
    pp_Input_InitPadHandlers(spr->render_slot, spr->tex_index, nat_map_n64(spr->info), spr->image, (u32)spr->x, (u32)spr->y,
                             (u32)spr->width, (u32)spr->height);
    blit_slot_crop_set((s32)spr->render_slot, (s32)spr->top, (s32)spr->bot, (s32)spr->left, (s32)spr->right);
    blit_slot_data_set((s32)spr->render_slot, (s32)spr->hide, (s32)spr->alpha, spr->state);
    blit_slot_flip_flag_set((s32)spr->render_slot, (s32)spr->flip);
    blit_slot_callback_flag_set((s32)spr->render_slot, spr->name == (u32)-1);
}

PPRet pp_thunk_UpdateBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_UpdateBlit((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_UpdateBlit = { "UpdateBlit", 0x80094EC8u, "i", 'v', 32, pp_thunk_UpdateBlit, 'g' };
