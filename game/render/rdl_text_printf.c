/*
 * rdl_text_printf -- printf(x, y, fmt, ...) of the text renderer: formats into a 256-byte buffer and draws it.
 *
 * (x, y, fmt, ...) go through vsprintf into a buffer, then pp_text_draw (0x800B71D4, a direct call) draws the buffer at (short x, short y).
 * Native: the arguments are a typed list (rdl_text.h); the 256-byte buffer is a local array that rdl_format (nat_format over the list) formats into.
 *
 * ROM: 0x800BE9E8 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rdl_text.h"

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);
void pp_text_draw(s16 x, s16 y, const u8 *object);

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args)
{
    u8 buf[256];

    memset(buf, 0, sizeof buf);
    rdl_format(buf, fmt, args);
    pp_text_draw((s16)x, (s16)y, buf);
}

PPRet pp_thunk_text_printf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const u8 *fmt = nat_bytes_view(a[2].v.i, 128);
    RdlArg args[RDL_MAXARGS + 1];

    rdl_args_from_pp(a, 3, fmt, args);
    pp_text_printf((s32)a[0].v.i, (s32)a[1].v.i, fmt, args);
    return r;
}
const PPPortInfo pp_info_text_printf = { "text_printf", 0x800BE9E8u, "iii", 'v', 32, pp_thunk_text_printf, 'h' };
