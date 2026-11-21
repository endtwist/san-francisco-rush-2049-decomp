/*
 * rdl_text_sprintf -- sprintf(dst, fmt, ...) of the text renderer: formats into a buffer with the library vsprintf.
 *
 * The ROM routine spills its argument registers to the caller's home slots and calls vsprintf (0x80002CD0) with ap = &a2, so the
 * variadic arguments are the slots after the format. Native: the arguments are a typed list (rdl_text.h), one per conversion of the
 * format; the words vsprintf walks are a local array, one word per argument, which stands in for the caller's slots. dst is a buffer
 * the caller owns and fmt a string; both are only handed to vsprintf (as N64 addresses until the switch, where nat_sprintf formats
 * into dst directly).
 *
 * ROM: 0x800B4360 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_stage.h"
#include "rdl_text.h"
#include "rom_calls.h"

#define FRAME_SIZE 160u      /* the original's frame: the argument slots start at its base (the slot of a2) */

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args)
{
    u32 va[RDL_VA_WORDS];
    u8 va_bytes[128] = { 0 };               /* the argument area vsprintf reads (128 bytes) */
    u32 va_addr;
    int n;
    s32 r;

    memset(va, 0, sizeof va);
    for (n = 0; args[n].k; n++)
        va[n] = args[n].k == 'p' ? (args[n].v.p ? nat_map_n64(args[n].v.p) : 0) : (u32)args[n].v.i;
    if (NAT_HARNESS()) {
        NAT_STAGE_U32V(NAT_FRAME_ADDR(FRAME_SIZE, 0), va, n);
        va_addr = NAT_FRAME_ADDR(FRAME_SIZE, 0);
    } else {
        int i;
        for (i = 0; i < RDL_VA_WORDS; i++) {      /* the running game: the words are a byte run in N64 order with an address of its own */
            va_bytes[4 * i] = (u8)(va[i] >> 24);
            va_bytes[4 * i + 1] = (u8)(va[i] >> 16);
            va_bytes[4 * i + 2] = (u8)(va[i] >> 8);
            va_bytes[4 * i + 3] = (u8)va[i];
        }
        va_addr = nat_local_bytes(va_bytes, sizeof va_bytes);
    }
    r = rom_vsprintf(nat_map_n64(dst), nat_map_n64(fmt), va_addr);
    if (!NAT_HARNESS())
        nat_local_release(va_bytes);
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
