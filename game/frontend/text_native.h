/*
 * text_native.h -- the native text and UI-draw functions of game/frontend, with the typed interfaces the HUD, front-end and camera
 * code call directly (by their pp_ names).
 *
 * ROM: none (declarations)
 */
#ifndef TEXT_NATIVE_H
#define TEXT_NATIVE_H
#include "native/types.h"

/* text style and drawing (frontend/text_*.c) */
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);
s8 pp_text_spacing_set(s8 value);
s32 pp_text_width(const u8 *str, s16 maxlen);
void pp_text_pulse_update(void);
void pp_text_font_tables_refresh(s32 force);   /* audio/text_font_tables_refresh.c */

/* the text display lock (frontend/text_draw_string.c): the queue of one message that serialises the text command queue */
void pp_text_lock_acquire(void);
void pp_text_lock_release(void);

/* the font changes under the text display lock (the HUD callbacks that draw text switch fonts this way); returns the previous font. A header function: each
 * caller makes the lock, the font change and the release itself, as the original's callers did. */
static inline s32 pp_text_font_set_locked(s32 selection)
{
    s32 old;

    pp_text_lock_acquire();
    old = pp_text_font_set(selection);
    pp_text_lock_release();
    return old;
}

/* UI boxes: records of ui_boxes (five blits each; frontend/ui_box_*.c, modes/ui_box_text_pair_set.c, audio/ui_box_release.c) */
UiBox *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_box_move_record(const UiBox *box, s32 x1, s32 y1, s32 x2, s32 y2);
void pp_ui_box_release(UiBox *box);
void pp_ui_box_text_pair_set(UiBox *box, const u8 *first, const u8 *second);   /* two 4-byte colours */

/* the screen fade (render/screen_fade_set.c) */
void screen_fade_set(f32 amount);

/* 2D draw state (frontend/ui_*.c) */
void pp_ui_draw_flags_set(u32 mask);
void pp_ui_draw_flags_clear(u32 mask);
void pp_ui_draw_mode_set(s32 mode);
void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank);
void pp_ui_palette_fade_set(void);   /* the palette call of the fade colour (its prim colour is ui_fill_rgb + ui_fill_alpha.fill_alpha, its env colour the bytes after it, the first word of ui_word_table: ui_palette_set.c) */

#endif
