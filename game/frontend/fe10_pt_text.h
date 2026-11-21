/*
 * fe10_pt_text.h -- the text and string helpers shared by the converted fe10_ptres.c, fe10_ptu.c and fe10_ptpg.c.
 *
 * The three files draw with the converted text callees (pp_text_*): they take typed pointers (a string is a `const u8 *`, a buffer a `u8 *`) and the font /
 * depth / colour setters take values. Text is drawn under the display lock queue that text_font_set is guarded by (the callers take it around every font
 * change). The strings of the language resource come from the table readers of native/nat_str.h; the few strings that live in the program's data
 * segment (format strings, the "computer player" name) are read by rom_text.
 */
#ifndef FE10_PT_TEXT_H
#define FE10_PT_TEXT_H
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "render/rdl_text.h"
#include "rom_calls.h"

s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);
s32 pp_text_width(const u8 *str, s16 maxlen);
s16 pp_text_line_height(void);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height);
void pp_results_menu_draw(void);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
void pp_text_mode_set(u32 first, u32 second);
s32 pp_font_size_set(s32 sel);
s16 pp_text_right_align_x(const u8 *str, s16 x);
s16 pp_text_center_x(const u8 *str, s16 x);
void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);
void pp_text_char_spacing_set(s16 a);
void pp_text_shadow_set(u32 first, u32 second);
s32 pp_unl_bitcount(u32 x, u8 n);

/* one argument of the text printer's argument list */
#define RDL_I(v) { 'i', { .i = (s32)(v) } }
#define RDL_S(str) { 'p', { .p = (str) } }
#define RDL_END { 0, { .i = 0 } }

/* the text drawing lock: osRecvMesg / osSendMesg on the queue the text routines share (the queue is not a typed object of the model yet) */
static inline u32 text_lock_queue(void) { return nat_map_n64(&arr_801461C0[4]); }

/* a font selection made under the lock */
static inline s32 font_locked(s32 font)
{
    s32 v;

    rom_osRecvMesg(text_lock_queue(), 0, 1);
    v = pp_text_font_set(font);
    rom_osSendMesg(text_lock_queue(), 0, 0);
    return v;
}

/* a string of the program's data segment: the bytes at its N64 address as the game reads them, made once per address */
static inline const u8 *rom_text(u32 n64)
{
    enum { ROM_TEXT_MAX = 96 };
    static u32 key[ROM_TEXT_MAX];
    static const u8 *view[ROM_TEXT_MAX];
    int i;

    for (i = 0; i < ROM_TEXT_MAX && key[i] != 0; i++)
        if (key[i] == n64)
            return view[i];
    if (i == ROM_TEXT_MAX)
        pp_fault("rom_text: too many strings", n64);
    key[i] = n64;
    view[i] = nat_bytes_view(n64, 64);
    return view[i];
}

/* entry k of the string table at byte offset `index_off` of the language header (the table the header's halfword names) */
static inline const u8 *lang_label(u32 index_off, u32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, index_off) * 4u + k * 4u);
}

/* the string at byte offset `off` of the language string list */
static inline const u8 *lang_string(u32 off) { return nat_str_entry(lang_text.strs, off); }

/* text centred on x: x - (width >> 1) with the unsigned shift of the original, both coordinates s16 */
static inline void text_centred(s32 x, s32 y, const u8 *s)
{
    u32 w = (u32)pp_text_width(s, -1);

    pp_text_draw((s16)((u32)x - (w >> 1)), (s16)y, s);
}

/* IDO float -> unsigned (trunc.w under RZ; >= 2^31 via the bias; negative -> 0xFFFFFFFF) */
static inline u32 float_to_u32(f32 v) { return pp_f2i_u32(v); }

/* the player a PlayerRec's first byte names (the byte at N64 +0 of the record, the high byte of its `car` word) */
static inline u8 player_first_byte(s32 player) { return (u8)((u32)NAT_AT(players, player).car >> 24); }

/* sprintf (buf, "%d:%02d.%03d"-style, minutes, seconds, milliseconds) of a time: (u32)(t / 60), (u32)t % 60, (u32)(t * 1000) % 1000 */
static inline void text_time(u8 *dst, const u8 *fmt, f32 t)
{
    u32 minutes = float_to_u32(t / 60.0f);
    u32 seconds = float_to_u32(t) % 0x3Cu;
    u32 millis = float_to_u32(t * 1000.0f) % 0x3E8u;
    RdlArg args[] = { RDL_I(minutes), RDL_I(seconds), RDL_I(millis), RDL_END };

    pp_text_sprintf(dst, fmt, args);
}
#endif
