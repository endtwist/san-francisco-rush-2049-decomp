/*
 * object_type_byte3_get — returns byte 3 of the current font header.
 *
 * Runs text_font_tables_refresh(0), which re-reads the font metrics address from
 * resource slot *0x80149780 into 0x801497F0 and, when it changed, rebuilds the
 * cached pointers: the entry table (12-byte entries after the 16-byte header,
 * at 0x80149800), the 256-entry id-to-index map at 0x80149878 and a few font
 * parameters. Then returns the byte at +3 of the header. The original file carries
 * private copies of res_slot_data_get (data word of the 20-byte resource slot at
 * 0x80156D38) and the empty res_debug_hook it calls.
 *
 * ROM: 0x800B3F28 (40 bytes)  object_type_byte3_get
 * ROM: 0x800B3D18  text_font_tables_refresh
 * ROM: 0x80096298  res_slot_data_get
 * ROM: 0x80096288  res_debug_hook
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank, a pointer of the model (native/nat_font.h); the refresh helper of the original is nat_text_font_tables_refresh without its force branch (every caller passes 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

u8 pp_object_type_byte3_get(void);

/* Header byte 3 of the current font's metrics. */
u8 pp_object_type_byte3_get(void)
{
    nat_text_font_tables_refresh();
    return text.bank->hdr.b3;
}

PPRet pp_thunk_object_type_byte3_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    NatFontAttach at;

    nat_font_attach(&at);
    r.i = pp_object_type_byte3_get();
    nat_font_detach(&at);
    return r;
}
const PPPortInfo pp_info_object_type_byte3_get = { "object_type_byte3_get", 0x800B3F28u, "", 'i', 8, pp_thunk_object_type_byte3_get, 'g' };
