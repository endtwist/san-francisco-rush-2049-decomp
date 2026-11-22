/*
 * rdl_text_printf -- printf(x, y, fmt, ...) of the text renderer: formats into a 256-byte buffer and draws it.
 *
 * (x, y, fmt, ...) go through vsprintf (0x80002CD0) into a buffer, then pp_text_draw (0x800B71D4, a direct call) draws the buffer at (short x, short y).
 * Native: the arguments are a typed list (rdl_text.h); the 256-byte buffer is a local array that gets its frame address for vsprintf,
 * which still takes N64 addresses (a libc routine with no typed version yet), and the words vsprintf walks are a local array, one word per argument.
 *
 * ROM: 0x800BE9E8 (size not recorded)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_stage.h"
#include "rdl_text.h"
#include "rom_calls.h"

#define FRAME_SIZE 424u      /* the original's frame: the 256-byte buffer, then the argument slots at +0x104 */
#define VA_OFFSET 0x104u

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);
void pp_text_draw(s16 x, s16 y, const u8 *object);

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args)
{
    u8 buf[256];
    u32 va[RDL_VA_WORDS];
    u8 va_bytes[128] = { 0 };               /* the argument area vsprintf reads (128 bytes) */
    u32 va_addr;
    u32 buf_addr;
    int n;

    memset(buf, 0, sizeof buf);
    memset(va, 0, sizeof va);
    for (n = 0; args[n].k; n++)
        va[n] = args[n].k == 'p' ? (args[n].v.p ? nat_map_n64(args[n].v.p) : 0) : (u32)args[n].v.i;
    buf_addr = nat_frame_local(buf, sizeof buf, FRAME_SIZE, 0);
    {
        int i;
        for (i = 0; i < RDL_VA_WORDS; i++) {      /* the words are a byte run in N64 order with an address of its own */
            va_bytes[4 * i] = (u8)(va[i] >> 24);
            va_bytes[4 * i + 1] = (u8)(va[i] >> 16);
            va_bytes[4 * i + 2] = (u8)(va[i] >> 8);
            va_bytes[4 * i + 3] = (u8)va[i];
        }
        va_addr = nat_local_bytes(va_bytes, sizeof va_bytes);
    }
    rom_vsprintf(buf_addr, nat_map_n64(fmt), va_addr);
    nat_local_release(va_bytes);
    pp_text_draw((s16)x, (s16)y, buf);
    nat_local_release(buf);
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
