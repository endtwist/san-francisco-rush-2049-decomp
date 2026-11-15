/* gamecore/wave2/musyx/overrides/func_800277D0.c — HAND decompilation (GSM 06.10 speech decoder,
 * hand-written assembly island; docs/034 sec. 4, docs/063 sec. 6).
 *   function : func_800277D0   ROM addr 0x800277D0   size 236 (+ 8-byte table at 0x800278BC)
 *   why      : assembly in the ROM (no C anywhere); written from the disassembly
 *              (tools/port2/musyx/mdisasm.py 0x800277D0 0xF4). Called by func_80026558 once per
 *              sub-frame as (xmaxc, Mc, xMc, erp).
 *   what     : GSM 06.10 4.2.15-4.2.17, RPE decoding + grid positioning:
 *                - xmaxc <= 7 (signed): exp / mant from the byte table that follows the code
 *                  (0x800278BC + xmaxc, s8: exp = b >> 4, mant = b & 7; the island locates it
 *                  with bltzal $zero, so a negative xmaxc reads the bytes before it — read from
 *                  the RDRAM mirror, never compiled in); else exp = (xmaxc - 8) >> 3,
 *                  mant = xmaxc & 7;
 *                - FAC = (mant << 11) + 0x47FF; temp2 = 6 - exp; temp3 = 1 << (temp2 - 1);
 *                - the 13 s16 xMc[i] are dequantised IN PLACE:
 *                  ((((xMc << 13) - 0x7000) * FAC + 0x4000) >> 15) + temp3) >> temp2
 *                  (32-bit wrapping multiply = mult/mflo; shifts by the low 5 bits);
 *                - erp[0..39] = 0, then erp[Mc + 3 i] = xMc[i].
 *              No stack, no return value (v0 is left as the caller had it).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_800277D0(u32 a0, u32 a1, u32 a2, u32 a3)
{
    s32 exp, mant, t2;
    u32 fac, t3;
    int i;
    if ((s32)(a0 - 7) > 0) {
        exp = (s32)(a0 - 8) >> 3;
        mant = (s32)(a0 & 7);
    } else {
        s32 b = pp_ld_s8(0x800278BCu + a0);
        exp = b >> 4;
        mant = b & 7;
    }
    fac = ((u32)mant << 11) + 0x47FFu;
    t2 = 6 - exp;
    t3 = 1u << ((u32)(t2 - 1) & 31);
    for (i = 0; i < 13; i++) {
        u32 x = ((u32)(s32)pp_ld_s16(a2 + 2u * i) << 13) - 0x7000u;
        s32 y = (s32)(x * fac + 0x4000u) >> 15;
        y = (s32)((u32)y + t3) >> ((u32)t2 & 31);
        pp_st_u16(a2 + 2u * i, (u16)y);
    }
    for (i = 0; i < 40; i++)
        pp_st_u16(a3 + 2u * i, 0);
    for (i = 0; i < 13; i++)
        pp_st_u16(a3 + 2u * a1 + 6u * i, pp_ld_u16(a2 + 2u * i));
}

PPRet pp_thunk_func_800277D0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_800277D0(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800277D0 = { "func_800277D0", 0x800277D0u, "iiii", 'v', 32, pp_thunk_func_800277D0, 'o' };
