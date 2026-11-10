/* gamecore/wave2/musyx/overrides/func_80026558.c — HAND decompilation (GSM 06.10 decoder).
 *   function : func_80026558   ROM addr 0x80026558   size 232
 *   why      : no C anywhere in the matching repo (no asm split either); written from the
 *              disassembly (tools/port2/musyx/mdisasm.py func_80026558).
 *   what     : GSM 06.10 frame decode, 8 arguments (o32: a0..a3 + 4 stack words):
 *              (state, LARc, Nc[4], bc[4], Mc[4], xmaxc[4], xMc[4][13], out).
 *              For each of the 4 sub-frames: RPE decoding island 0x800277D0(xmaxc, Mc, xMc,
 *              erp = 40 x s16 local) then long-term synthesis island 0x800278C4(state, Nc, bc,
 *              erp); finally func_80026360(state, LARc, state, out) (LAR decode + short-term
 *              synthesis).  The ROM also writes its advanced Mc/xmaxc/xMc pointers back into
 *              the caller's o32 argument slots (sp+0x10..0x18 of the caller): dead stores in
 *              the callee-owned home area, not modelled (no caller reads them).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80026558(u32 st, u32 larc, u32 nc, u32 bc, u32 mc, u32 xmaxc, u32 xmc, u32 out)
{
    PP_FRAME(fp, 0x98);
    u32 erp = fp + 0x44u;
    int k;
    for (k = 0; k < 4; k++) {
        pp_call_v(0x800277D0u, "iiii", "gsm_rpe_800277D0", 4,
                  pp_ai((u32)(s32)pp_ld_s16(xmaxc)), pp_ai((u32)(s32)pp_ld_s16(mc)), pp_ai(xmc), pp_ai(erp));
        pp_call_v(0x800278C4u, "iiii", "gsm_ltp_800278C4", 4,
                  pp_ai(st), pp_ai((u32)(s32)pp_ld_s16(nc)), pp_ai((u32)(s32)pp_ld_s16(bc)), pp_ai(erp));
        xmaxc += 2; bc += 2; nc += 2; mc += 2; xmc += 0x1A;
    }
    pp_call_v(0x80026360u, "iiii", "func_80026360", 4, pp_ai(st), pp_ai(larc), pp_ai(st), pp_ai(out));
}

PPRet pp_thunk_func_80026558(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80026558(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i, a[7].v.i);
    return r;
}
const PPPortInfo pp_info_func_80026558 = { "func_80026558", 0x80026558u, "iiiiiiii", 'v', 32, pp_thunk_func_80026558, 'o' };
