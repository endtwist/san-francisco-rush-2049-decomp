/*
 * text_line_height — returns the line height of the current font.
 *
 * Byte +2 plus byte +3 of the font record (ROM: 0x801497F0) plus the signed byte 0x80149B60.
 *
 * ROM: 0x800B3F50 (84 bytes)
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank, a pointer of the model (native/nat_font.h); the refresh helper of the original is nat_text_font_tables_refresh without its force branch (every caller passes 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

s16 pp_text_line_height(void);

/* The line height of the current font: header bytes b2 and b3 of the font metrics plus the line gap. */
s16 pp_text_line_height(void)
{
    NlFontMetrics *bank;
    u8 first;

    nat_text_font_tables_refresh();
    bank = text.bank;
    first = bank->hdr.b3;
    nat_text_font_tables_refresh();
    bank = text.bank;       /* the original reads the font pointer again after the second refresh */
    return (s16)(text.line_gap + bank->hdr.b2 + first);
}

PPRet pp_thunk_text_line_height(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    nat_font_attach();
    r.i = (u32)(s32)pp_text_line_height();
    return r;
}
const PPPortInfo pp_info_text_line_height = { "text_line_height", 0x800B3F50u, "", 'i', 16, pp_thunk_text_line_height, 'g' };
