/* gamecore/wave2/musyx/overrides/func_800278C4.c — HAND decompilation (GSM 06.10 speech decoder,
 * hand-written assembly island; docs/034 sec. 4, docs/063 sec. 6).
 *   function : func_800278C4   ROM addr 0x800278C4   size 180 (+ 4 x u16 QLB table at 0x80027978)
 *   why      : assembly in the ROM (no C anywhere); written from the disassembly
 *              (tools/port2/musyx/mdisasm.py 0x800278C4 0xB4). Called by func_80026558 once per
 *              sub-frame as (state, Nc, bc, erp).
 *   what     : GSM 06.10 4.3.2 long-term synthesis filter:
 *                - nrp (s16 state +0x166) = Nc when 40 <= Nc <= 120, else the previous nrp;
 *                - brp = u16 QLB[bc] from the table after the code (0x80027978 + 2 bc, lhu;
 *                  bc outside 0..3 reads the following code bytes — read from the mirror);
 *                - the 160-sample drp history (s16 state +0x00..) moves down by 40 (120
 *                  halfword copies state[k] = state[k + 40]);
 *                - drp[k] (state +0xF0 + 2k), k = 0..39 = erp[k] + ((drp[k - nrp] * brp
 *                  + 0x4000) >> 15), in order (reads of drp[k - nrp] for nrp < 40 see this
 *                  loop's own stores), 32-bit wrapping, stored as s16.
 *              No stack, no return value.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_800278C4(u32 a0, u32 a1, u32 a2, u32 a3)
{
    s32 nrp = pp_ld_s16(a0 + 0x166);
    u32 brp;
    int k;
    if ((s32)(a1 - 0x28) >= 0 && (s32)(a1 - 0x78) <= 0)
        nrp = (s32)a1;
    pp_st_u16(a0 + 0x166, (u16)nrp);
    brp = pp_ld_u16(0x80027978u + a2 + a2);
    for (k = 0; k < 120; k++)
        pp_st_u16(a0 + 2u * k, pp_ld_u16(a0 + 0x50 + 2u * k));
    for (k = 0; k < 40; k++) {
        u32 src = a0 - 2u * (u32)nrp + 2u * k;
        s32 t = (s32)((u32)(s32)pp_ld_s16(src + 0xF0) * brp + 0x4000u) >> 15;
        t = (s32)((u32)t + (u32)(s32)pp_ld_s16(a3 + 2u * k));
        pp_st_u16(a0 + 0xF0 + 2u * k, (u16)t);
    }
}

PPRet pp_thunk_func_800278C4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_800278C4(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800278C4 = { "func_800278C4", 0x800278C4u, "iiii", 'v', 32, pp_thunk_func_800278C4, 'o' };
