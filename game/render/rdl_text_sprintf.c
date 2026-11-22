/*
 * rdl_text_sprintf -- sprintf(dst, fmt, ...) of the text renderer: formats into a buffer with the library vsprintf.
 *
 * The ROM routine spills its argument registers to the caller's home slots and calls vsprintf (0x80002CD0) with ap = &a2, so the
 * variadic arguments are the slots after the format. Native: the arguments are a typed list (rdl_text.h), one per conversion of the
 * format; the words pp_vsprintf (native/nat_vsprintf.h, a direct call) walks are a local byte array, one big-endian word per argument, which stands in
 * for the caller's slots. dst and fmt are native pointers formatted into directly; a "%s" string gets an address for the length of the call.
 *
 * ROM: 0x800B4360 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_stage.h"
#include "native/nat_vsprintf.h"
#include "rdl_text.h"
#include "rom_calls.h"


s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args)
{
    u8 va_bytes[128] = { 0 };               /* the argument area vsprintf reads (128 bytes): one big-endian word per argument */
    NatVa va = { va_bytes, sizeof va_bytes, 0 };
    const void *strs[RDL_VA_WORDS];         /* the "%s" strings given an address for the call */
    int nstr = 0;
    int n;
    s32 r;

    for (n = 0; args[n].k; n++) {
        u32 word;

        if (args[n].k == 'p') {
            const u8 *s = (const u8 *)args[n].v.p;

            word = 0;
            if (s) {                        /* a "%s" word is the address of its string: a local buffer or a literal has none until it is given one */
                word = nat_local_bytes((void *)s, (u32)strlen((const char *)s) + 1);
                strs[nstr++] = s;
            }
        } else {
            word = (u32)args[n].v.i;
        }
        va_bytes[4 * n] = (u8)(word >> 24);
        va_bytes[4 * n + 1] = (u8)(word >> 16);
        va_bytes[4 * n + 2] = (u8)(word >> 8);
        va_bytes[4 * n + 3] = (u8)word;
    }
    r = pp_vsprintf(dst, fmt, &va);
    while (nstr > 0)
        nat_local_release((void *)strs[--nstr]);
    return r;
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
