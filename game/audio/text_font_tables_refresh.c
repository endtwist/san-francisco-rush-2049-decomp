/*
 * text_font_tables_refresh — rebuilds the text font tables (the name does not
 * match).
 *
 * Despite the name this is font setup. The font data comes from the resource
 * slot whose index is in 0x80149780. If `force` is set or the data pointer
 * differs from the cached one (0x801497F0) the pointer is cached, the table of
 * 12-byte glyph records (16 bytes into the data, count in header byte +12) is
 * recorded at 0x80149800, per-glyph pointers are filled in when header byte
 * +10 is nonzero, and the 256 s16 at 0x80149878 (indexed by character code,
 * taken from record byte +4) are set to -1 and then to the glyph index. With
 * `force`, the header's texture count (+11) of 36-byte texture definitions
 * (from the bank given by 0x801497A4 in table 0x80151AE8) are listed at
 * 0x80149820, and header bytes +4 and +8 are copied to 0x80149B60 and
 * 0x80149B70. In every case 0x80149B08 is set to 4 (header mode +1 == 1) or 3
 * and 0x80149B28 to 0 or 1 accordingly.
 *
 * ROM: 0x800B3D18 (488 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

void pp_text_font_tables_refresh(s32 force);

/* text_font_tables_refresh @ 0x800B3D18. The font file is the loader's NlFontMetrics (header and glyph records), reached through the
 * address word the slot data holds (nat_font.h); the glyph records of a font with kerning data get the addresses of their kerning rows
 * (the rows follow the glyph records, table_count bytes each). Header bytes: +1 mode, +4 line gap, +8 character gap, +10 kerning flag,
 * +11 texture count, +12 glyph count. */
void pp_text_font_tables_refresh(s32 force)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, text.font_slot);
    NatFontSlotData *data = (NatFontSlotData *)nat_map_host(slot->p0C);
    u32 p = data->bank;
    NlFontMetrics *bank;
    s32 i;
    if (force || p != text.bank) {
        text.bank = p;
        text.glyphs = p + NL_FONTHDR_SIZE;
        bank = nat_font_bank(text.bank);
        p += (u32)(bank->hdr.table_count * 12) * 1u + NL_FONTHDR_SIZE;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = p;
                p += (u32)(s32)bank->hdr.table_count * 1u;
            }
        }
        for (i = 0; i < 256; i++)
            text.char_to_glyph[i] = -1;
        for (i = 0; i < bank->hdr.table_count; i++)
            text.char_to_glyph[bank->glyph[i].code] = (s16)i;
    }
    bank = nat_font_bank(text.bank);
    if (force) {
        for (i = 0; i < bank->hdr.b11; i++)
            NAT_AT(text.page_tex, i) = (s32)NAT_AT(arr_80151AE8, text.tex_slot).first + i * 36;
        text.line_gap = (s8)bank->hdr.b4;
        text.char_gap = bank->hdr.char_gap;
    }
    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}

PPRet pp_thunk_text_font_tables_refresh(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    NatFontAttach at;

    nat_font_attach(&at);
    pp_text_font_tables_refresh((s32)a[0].v.i);
    nat_font_detach(&at);
    return r;
}
const PPPortInfo pp_info_text_font_tables_refresh = { "text_font_tables_refresh", 0x800B3D18u, "i", 'v', 32, pp_thunk_text_font_tables_refresh, 'g' };
