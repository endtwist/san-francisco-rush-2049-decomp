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

#define RDL_SPRINTF_MAX 4096    /* the longest text a thunk call formats (the game's buffers are 256 bytes or less) */

PPRet pp_thunk_text_sprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const u8 *fmt = nat_bytes_view(a[1].v.i, 128);
    RdlArg args[RDL_MAXARGS + 1];
    u8 out[RDL_SPRINTF_MAX];
    s32 n, i;

    rdl_args_from_pp(a, 2, fmt, args);
    n = pp_text_sprintf(out, fmt, args);
    if (n < 0 || n >= (s32)sizeof out)
        pp_fault("text_sprintf: formatted text longer than the thunk buffer", (u32)n);
    /* the caller's buffer is a word run of its emulated frame or of the native state: the text and its NUL go in byte by byte */
    for (i = 0; i <= n; i++)
        nt_wr8(a[0].v.i + (u32)i, out[i]);
    r.i = (u32)n;
    return r;
}
const PPPortInfo pp_info_text_sprintf = { "text_sprintf", 0x800B4360u, "ii", 'v', 32, pp_thunk_text_sprintf, 'h' };
