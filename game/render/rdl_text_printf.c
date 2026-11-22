/*
 * rdl_text_printf -- printf(x, y, fmt, ...) of the text renderer: formats into a 256-byte buffer and draws it.
 *
 * (x, y, fmt, ...) go through vsprintf into a buffer, then pp_text_draw (0x800B71D4, a direct call) draws the buffer at (short x, short y).
 * Native: the arguments are a typed list (rdl_text.h); the 256-byte buffer is a local array that pp_vsprintf (direct call, native/nat_vsprintf.h) formats into,
 * and the words it walks are a local array, one big-endian word per argument ("%s" words are the N64 address of the string).
 *
 * ROM: 0x800BE9E8 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_vsprintf.h"
#include "rdl_text.h"

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);
void pp_text_draw(s16 x, s16 y, const u8 *object);

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args)
{
    u8 buf[256];
    u8 va_bytes[128] = { 0 };                   /* the argument area vsprintf reads (128 bytes): one big-endian word per argument */
    NatVa va = { va_bytes, sizeof va_bytes, 0 };
    int n;

    memset(buf, 0, sizeof buf);
    for (n = 0; args[n].k; n++) {
        u32 word = args[n].k == 'p' ? (args[n].v.p ? nat_map_n64(args[n].v.p) : 0) : (u32)args[n].v.i;     /* a "%s" word is the address of its string */

        va_bytes[4 * n] = (u8)(word >> 24);
        va_bytes[4 * n + 1] = (u8)(word >> 16);
        va_bytes[4 * n + 2] = (u8)(word >> 8);
        va_bytes[4 * n + 3] = (u8)word;
    }
    pp_vsprintf(buf, fmt, &va);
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
