/*
 * attract_text_draw — blit callback of the attract-mode hint pages.
 *
 * Hides the blit (UpdateBlit) unless the game state has the attract bit set and hints_enabled is not 0. Otherwise it draws the page title (the string table entry that
 * hint_index selects) and under it the page's lines (hint_line_count of them, from hint_texts), at the corner hint_corner names.
 *
 * ROM: 0x8010A53C (616 bytes)
 * Native: the blit is a `Blit *`; the title is the entry that the header halfword 0 indexes in lang_text.strings (native/lang_table.h); the page lines are the strs of
 * hint_texts (pointers to static strings, handed on to text_draw).
 */
#include "native/nat_bounds.h"
#include "native/lang_table.h"
#include "native/nat_locks.h"

void pp_UpdateBlit(Blit *spr);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_color_set(s32 mode);

static void text_at(s32 x, s32 y, const u8 *s)
{
    pp_text_draw((s16)x, (s16)y, s);
}

s32 pp_attract_text_draw(Blit *blt)
{
    s32 hv = (gstate & 8) == 0;
    s32 hide;
    s32 x, y, i;

    if (!hv) hv = hints_enabled == 0;
    hide = blt->hide;
    if (hv != hide) {
        blt->hide = (s8)(u8)hv;
        pp_UpdateBlit(blt);
        hide = blt->hide;
    }
    if (hide != 0) return 1;
    switch ((u32)hint_corner) {
    case 0: x = 30; y = 30; break;
    case 1: x = 0x122 - (s32)hint_width; y = 30; break;
    case 2: x = 30; y = 0x9B - (s32)hint_line_count * 10; break;
    default: x = 0x122 - (s32)hint_width; y = 0x9B - (s32)hint_line_count * 10; break;
    }
    nat_font_set_locked(0xB);
    pp_text_color_set(0xE);
    x = (s16)x;
    text_at(x, y, lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, 0) * 4u + (u32)(hint_index * 4)));
    pp_text_color_set(1);
    y += 15;
    for (i = 0; i < (s32)hint_line_count; i++, y += 10)
        text_at(x, y, (const u8 *)NAT_AT(hint_texts, hint_index).strs[nat_index(i, 11, __LINE__)]);
    return 1;
}
