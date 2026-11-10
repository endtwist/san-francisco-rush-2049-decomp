/* gamecore/wave2/musyx/overrides/func_800268D0.c — HAND decompilation (speech stream -> GSM).
 *   function : func_800268D0   ROM addr 0x800268D0   size 3840
 *   why      : no C anywhere in the matching repo (no asm split either); written from the
 *              disassembly (tools/port2/musyx/mdisasm.py func_800268D0).
 *   what     : decodes one 160-sample speech frame (a1 = s16 out[160]) from a bit stream in
 *              the decoder state (a0): a 1024-word ring at +0x1A0, bit position u32 +0x11C8,
 *              LSB-first bits.  Counters s16 +0x18A (speech frames left) / +0x18C (silence
 *              frames left).  When both are 0 a 1-bit header is read: 1 -> +0x18C = 4 bits
 *              + 1, 0 -> +0x18A = 7 bits + 1.  Then, if +0x18C != 0: out is cleared
 *              (bzero 0x80008590, 0x140 bytes) and +0x18C--; else the GSM 06.10 parameters
 *              are read with these widths (LARc 6,6,5,5,4,4,3,3; per sub-frame Nc 7, bc 2,
 *              Mc 2, xmaxc 6, 13 x xMc 3) into s16 locals, +0x18A--, and func_80026558
 *              decodes them.  The position is stored back; returns 0.
 *              The ROM's inlined bit reader is kept exactly, including taking the
 *              word-refill path when exactly n bits remain (shift by 0, 32 bits left).
 */
#include "pp_rt.h"

typedef struct { u32 st, t0, v0; s32 v1; } Bits;

/* n-bit read; the ROM stores the low part before the refill and ORs the high part in,
 * which leaves the same final value in memory: only the final value is stored here */
static u32 getbits(Bits *b, s32 n)
{
    u32 x;
    if (b->v1 >= n + 1) {
        x = b->v0 & ((1u << n) - 1u);
        b->v0 >>= n;
        b->v1 -= n;
        return x;
    }
    x = ((1u << (b->v1 & 31)) - 1u) & b->v0;
    b->t0 += 32u;
    b->v0 = pp_ld_u32(b->st + 0x1A0u + ((((s32)b->t0 >> 5) & 0x3FF) << 2));
    if (b->v1 != n)
        x |= (b->v0 & ((1u << ((n - b->v1) & 31)) - 1u)) << (b->v1 & 31);
    b->v0 >>= (n - b->v1) & 31;
    b->v1 += 32 - n;
    return x;
}

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
u32 pp_func_800268D0(u32 st, u32 out)
{
    PP_FRAME(fp, 0xF8);
    static const s32 larw[8] = { 6, 6, 5, 5, 4, 4, 3, 3 };
    u32 larc = fp + 0xE8u, nc = fp + 0xE0u, bc = fp + 0xD0u, mc = fp + 0xD8u;
    u32 xmaxc = fp + 0xC8u, xmc = fp + 0x60u;
    Bits b;
    int i, k;
    b.st = st;
    b.t0 = pp_ld_u32(st + 0x11C8u);
    b.v0 = pp_ld_u32(st + 0x1A0u + ((((s32)b.t0 >> 5) & 0x3FF) << 2)) >> (b.t0 & 31);
    b.v1 = 32 - (s32)(b.t0 & 31);
    if (pp_ld_s16(st + 0x18Au) == 0 && pp_ld_s16(st + 0x18Cu) == 0) {
        if (getbits(&b, 1)) {
            pp_st_u16(st + 0x18Cu, (u16)getbits(&b, 4));
            pp_st_u16(st + 0x18Cu, (u16)(pp_ld_s16(st + 0x18Cu) + 1));
        } else {
            pp_st_u16(st + 0x18Au, (u16)getbits(&b, 7));
            pp_st_u16(st + 0x18Au, (u16)(pp_ld_s16(st + 0x18Au) + 1));
        }
    }
    if (pp_ld_s16(st + 0x18Cu) != 0) {
        pp_call_v(0x80008590u, "ii", "bzero", 2, pp_ai(out), pp_ai(0x140));
        pp_st_u16(st + 0x18Cu, (u16)(pp_ld_s16(st + 0x18Cu) - 1));
    } else {
        for (i = 0; i < 8; i++)
            pp_st_u16(larc + 2u * i, (u16)getbits(&b, larw[i]));
        for (k = 0; k < 4; k++) {
            pp_st_u16(nc + 2u * k, (u16)getbits(&b, 7));
            pp_st_u16(bc + 2u * k, (u16)getbits(&b, 2));
            pp_st_u16(mc + 2u * k, (u16)getbits(&b, 2));
            pp_st_u16(xmaxc + 2u * k, (u16)getbits(&b, 6));
            for (i = 0; i < 13; i++)
                pp_st_u16(xmc + 0x1Au * k + 2u * i, (u16)getbits(&b, 3));
        }
        pp_st_u16(st + 0x18Au, (u16)(pp_ld_s16(st + 0x18Au) - 1));
        pp_call_v(0x80026558u, "iiiiiiii", "func_80026558", 8, pp_ai(st), pp_ai(larc), pp_ai(nc), pp_ai(bc),
                  pp_ai(mc), pp_ai(xmaxc), pp_ai(xmc), pp_ai(out));
    }
    pp_st_u32(st + 0x11C8u, (b.t0 & ~31u) - (u32)b.v1 + 32u);
    return 0;
}

PPRet pp_thunk_func_800268D0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_func_800268D0(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800268D0 = { "func_800268D0", 0x800268D0u, "ii", 'i', 32, pp_thunk_func_800268D0, 'o' };
