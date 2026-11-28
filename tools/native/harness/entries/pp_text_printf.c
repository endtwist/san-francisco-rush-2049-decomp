/*
 * pp_text_printf -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The function keeps its registry entry (a render adapter port with a variable argument list), so the harness would start it through that entry, which
 * prepares nothing. The text_draw it calls runs for real on the font, the texture banks and the glyph page textures, which the state import leaves as
 * tokens: this entry makes them (dc_text.h) and then does what the registry thunk does.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "dc_text.h"

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);

static PPRet dc_thunk_pp_text_printf(const PPArg *a)
{
    PPRet r;
    const u8 *fmt;
    RdlArg args[RDL_MAXARGS + 1];

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_text_prepare();
    fmt = n64_bytes_view(a[2].v.i, 128);
    rdl_args_from_pp(a, 3, fmt, args);
    pp_text_printf((s32)a[0].v.i, (s32)a[1].v.i, fmt, args);
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_text_printf = { "text_printf", 0x800BE9E8u, "iii", 'v', 32, dc_thunk_pp_text_printf, 'g' };
