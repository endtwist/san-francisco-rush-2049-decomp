/*
 * text_native.h -- the native text and UI-draw functions of game/frontend, with the typed interfaces the HUD, front-end and camera
 * code call directly (the registry names of these functions, text_draw() and so on, are not used).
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
void pp_text_font_set_locked(s32 selection);   /* pp_text_font_set between acquire and release (frontend/text_font_set.c) */

/* 2D draw state (frontend/ui_*.c) */
void pp_ui_draw_flags_set(u32 mask);
void pp_ui_draw_flags_clear(u32 mask);
void pp_ui_draw_mode_set(s32 mode);
void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank);

#endif
