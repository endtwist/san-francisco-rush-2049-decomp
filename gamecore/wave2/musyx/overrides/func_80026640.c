/* gamecore/wave2/musyx/overrides/func_80026640.c — HAND decompilation (GSM 06.10 decoder).
 *   function : func_80026640   ROM addr 0x80026640   size 656
 *   why      : no C anywhere in the matching repo (no asm split either); written from the
 *              disassembly (tools/port2/musyx/mdisasm.py func_80026640).
 *   what     : gsm_decode(state, frame, out): unpacks one 33-byte GSM 06.10 frame (no magic
 *              nibble check: the low nibble of byte 0 is LARc[0]'s high bits) into LARc[8],
 *              then per sub-frame Nc, bc, Mc, xmaxc and 13 xMc (7 bytes each), held in s16
 *              locals of its frame, and calls func_80026558 (frame decode) with them; returns 0.
 *              No static caller (reached through a pointer).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
u32 pp_func_80026640(u32 st, u32 c, u32 out)
{
    PP_FRAME(fp, 0xE0);
    u32 larc = fp + 0xD0u, nc = fp + 0xC8u, bc = fp + 0xB8u, mc = fp + 0xC0u;
    u32 xmaxc = fp + 0xB0u, xmc = fp + 0x48u;
    int k;
#define B(i) ((u32)pp_ld_u8(c + (i)))
#define S(a, v) pp_st_u16((a), (u16)(v))
    S(larc + 0x0, (B(0) & 0xF) << 2 | ((B(1) >> 6) & 3));
    S(larc + 0x2, B(1) & 0x3F);
    S(larc + 0x4, (B(2) >> 3) & 0x1F);
    S(larc + 0x6, (B(2) & 7) << 2 | ((B(3) >> 6) & 3));
    S(larc + 0x8, (B(3) >> 2) & 0xF);
    S(larc + 0xA, (B(3) & 3) << 2 | ((B(4) >> 6) & 3));
    S(larc + 0xC, (B(4) >> 3) & 7);
    S(larc + 0xE, B(4) & 7);
    c += 5;
    for (k = 0; k < 4; k++, c += 7) {
        u32 x = xmc + 0x1Au * k;
        S(nc + 2u * k, (B(0) >> 1) & 0x7F);
        S(bc + 2u * k, (B(0) & 1) << 1 | ((B(1) >> 7) & 1));
        S(mc + 2u * k, (B(1) >> 5) & 3);
        S(xmaxc + 2u * k, (B(1) & 0x1F) << 1 | ((B(2) >> 7) & 1));
        S(x + 0x00, (B(2) >> 4) & 7);
        S(x + 0x02, (B(2) >> 1) & 7);
        S(x + 0x04, (B(2) & 1) << 2 | ((B(3) >> 6) & 3));
        S(x + 0x06, (B(3) >> 3) & 7);
        S(x + 0x08, B(3) & 7);
        S(x + 0x0A, (B(4) >> 5) & 7);
        S(x + 0x0C, (B(4) >> 2) & 7);
        S(x + 0x0E, (B(4) & 3) << 1 | ((B(5) >> 7) & 1));
        S(x + 0x10, (B(5) >> 4) & 7);
        S(x + 0x12, (B(5) >> 1) & 7);
        S(x + 0x14, (B(5) & 1) << 2 | ((B(6) >> 6) & 3));
        S(x + 0x16, (B(6) >> 3) & 7);
        S(x + 0x18, B(6) & 7);
    }
#undef B
#undef S
    pp_call_v(0x80026558u, "iiiiiiii", "func_80026558", 8, pp_ai(st), pp_ai(larc), pp_ai(nc), pp_ai(bc),
              pp_ai(mc), pp_ai(xmaxc), pp_ai(xmc), pp_ai(out));
    return 0;
}

PPRet pp_thunk_func_80026640(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_func_80026640(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80026640 = { "func_80026640", 0x80026640u, "iii", 'i', 32, pp_thunk_func_80026640, 'o' };
