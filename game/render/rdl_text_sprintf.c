/*
 * rdl_text_sprintf -- sprintf(dst, fmt, ...) of the text renderer: formats into a buffer with the library vsprintf.
 *
 * The ROM routine spills its argument registers to the caller's home slots and calls vsprintf (0x80002CD0) with ap = &a2, so the
 * variadic arguments are the slots after the format. Native: the arguments are a typed list (rdl_text.h), one per conversion of the
 * format; rdl_format (nat_format over the list) reads them in order. dst, fmt and the "%s" strings are native pointers formatted from and into directly.
 *
 * ROM: 0x800B4360 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rdl_text.h"


s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args)
{
    return rdl_format(dst, fmt, args);
}

PPRet pp_thunk_text_sprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const u8 *fmt = nat_bytes_view(a[1].v.i, 128);
    RdlArg args[RDL_MAXARGS + 1];

    rdl_args_from_pp(a, 2, fmt, args);
    r.i = (u32)pp_text_sprintf((u8 *)nat_ptr(a[0].v.i), fmt, args);
    return r;
}
const PPPortInfo pp_info_text_sprintf = { "text_sprintf", 0x800B4360u, "ii", 'v', 32, pp_thunk_text_sprintf, 'h' };
