/* gamecore/wave2/musyx/overrides/func_80027B44.c — HAND decompilation (GSM 06.10 speech decoder,
 * hand-written assembly island; docs/034 sec. 4, docs/063 sec. 6).
 *   function : func_80027B44   ROM addr 0x80027B44   size 652 (entry .. 0x80027DCC; its sample
 *              loop is the code at 0x80027980..0x80027B40, entered with bal)
 *   why      : assembly in the ROM (no C anywhere); written from the disassembly
 *              (tools/port2/musyx/mdisasm.py 0x80027980 0x450). Called by func_80026360 as
 *              (state, wt, sr).
 *   what     : GSM 06.10 4.2.9-4.2.10 + 4.3.4 + 4.3.5 (short-term synthesis, de-emphasis,
 *              upscaling), 160 samples in the standard's four interpolation phases:
 *                - LARpp_j = the slot func_80026360 just wrote (state +0x168 + 16 j, j = s16
 *                  +0x188), LARpp_j-1 = the other slot;
 *                - phase k = 0..12 / 13..26 / 27..39 / 40..159: LARp = j-1>>2 + j-1>>1 + j>>2 /
 *                  j-1>>1 + j>>1 / j-1>>2 + j>>1 + j>>2 / j (arithmetic shifts of s16);
 *                - LARp -> rp: |x| < 11059: 2|x|; < 20070: |x| + 11059; else |x|/4 + 26112;
 *                  min 0x7FFF, sign restored, kept as 16 bits (sign-extended when used);
 *                - per sample: sri = wt[k]; for i = 7..0: sri -= MR(v[i], rp[i]),
 *                  v[i+1] = v[i] + MR(rp[i], sri) (i < 7); v[0] = sri; MR(a, b) =
 *                  (a * b + 0x4000) >> 15 with a 32-bit wrapping product and NO saturation (the
 *                  island has none; v[] are the 8 u32 words at state +0x140);
 *                - msr = sri + MR(0x6E14, msr) (32-bit while running, s16 at +0x164 at the
 *                  end); out = msr << 1, saturated to s16 when (x >> 15) + 1 >> 1 != 0,
 *                  & 0xFFF8, stored to sr[k].
 *              The island saves ra / a0..a3 / s0..s7 in a 0x44-byte frame and restores them:
 *              no register result (v0 untouched).
 */
#include "pp_rt.h"

static s32 mr(u32 a, u32 b)
{
    return (s32)(a * b + 0x4000u) >> 15;
}

/* 0x80027D7C: LARp -> rp (16 bits) */
static u32 lar_to_rp(s32 t2)
{
    int neg = 0;
    s32 at;
    if (t2 < 0) { t2 = -t2; neg = 1; }
    if (t2 - 0x2B33 < 0)
        at = t2 << 1;
    else if (t2 - 0x4E66 < 0)
        at = t2 + 0x2B33;
    else
        at = (t2 >> 2) + 0x6600;
    t2 = at - 0x7FFF > 0 ? 0x7FFF : at;
    if (neg)
        t2 = -t2;
    return (u32)t2 & 0xFFFF;
}

static s32 sx16(u32 v) { return (s32)(s16)(u16)v; }

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80027B44(u32 a0, u32 a1, u32 a2)
{
    static const u32 wt_off[4] = {0, 0x1A, 0x36, 0x50}, count[4] = {13, 14, 13, 120};
    u32 v[8], cur, prv;
    s32 msr;
    int ph, i;
    u32 k;
    for (i = 0; i < 8; i++)
        v[i] = pp_ld_u32(a0 + 0x140 + 4u * i);
    msr = pp_ld_s16(a0 + 0x164);
    cur = a0 + 0x168; prv = cur + 0x10;
    if (pp_ld_s16(a0 + 0x188) != 0) { cur = a0 + 0x178; prv = a0 + 0x168; }
    for (ph = 0; ph < 4; ph++) {
        s32 rp[8];
        for (i = 0; i < 8; i++) {
            s32 c = pp_ld_s16(cur + 2u * i), p = pp_ld_s16(prv + 2u * i), x;
            switch (ph) {
            case 0: x = (c >> 2) + (p >> 1) + (p >> 2); break;
            case 1: x = (c >> 1) + (p >> 1); break;
            case 2: x = (c >> 2) + ((p >> 2) + (c >> 1)); break;
            default: x = c; break;
            }
            rp[i] = sx16(lar_to_rp(x));
        }
        u32 wt = a1 + wt_off[ph], sr = a2 + wt_off[ph];
        for (k = 0; k < count[ph]; k++) {
            s32 sri = pp_ld_s16(wt + 2u * k), x, at;
            sri -= mr(v[7], (u32)rp[7]);
            for (i = 6; i >= 0; i--) {
                sri -= mr(v[i], (u32)rp[i]);
                v[i + 1] = (u32)mr((u32)rp[i], (u32)sri) + v[i];
            }
            v[0] = (u32)sri;
            msr = (s32)((u32)sri + (u32)mr(0x6E14u, (u32)msr));
            x = (s32)((u32)msr << 1);
            at = ((x >> 15) + 1) >> 1;
            if (at != 0)
                x = at < 0 ? -0x8000 : 0x7FFF;
            pp_st_u16(sr + 2u * k, (u16)((u32)x & 0xFFF8u));
        }
    }
    for (i = 0; i < 8; i++)
        pp_st_u32(a0 + 0x140 + 4u * i, v[i]);
    pp_st_u16(a0 + 0x164, (u16)msr);
}

PPRet pp_thunk_func_80027B44(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80027B44(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80027B44 = { "func_80027B44", 0x80027B44u, "iii", 'v', 32, pp_thunk_func_80027B44, 'o' };
