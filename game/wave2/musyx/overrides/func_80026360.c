/* gamecore/wave2/musyx/overrides/func_80026360.c — HAND decompilation (GSM 06.10 decoder).
 *   function : func_80026360   ROM addr 0x80026360   size 504
 *   why      : no C anywhere in the matching repo (no asm split either); written from the
 *              disassembly (tools/port2/musyx/mdisasm.py func_80026360).
 *   what     : GSM 06.10 LAR decoding (4.2.8 "Decoding of the coded Log.-Area Ratios"):
 *              the 8 coded LARc[i] (s16 at a1) become LARpp[i] = ((LARc - MIC) << 10) * INVA
 *              + B', >> 15, << 1, stored in one of two 8 x s16 slots of the decoder state
 *              (a0 + 0x168 + 16 * j, j = s16 at a0 + 0x188); then the short-term synthesis
 *              asm island 0x80027B44(state, a2, a3) runs and j is toggled (j ^= 1).
 *              All arithmetic is 32-bit wrapping (multu low word), as in the ROM.
 */
#include "pp_rt.h"

static const struct { s32 mic; u32 inva; u32 b; } K[8] = {
    { 32, 0x3333u, 0x00004000u }, { 32, 0x3333u, 0x00004000u },
    { 16, 0x3333u, 0xFCCD1000u }, { 16, 0x3333u, 0x04003C00u },
    {  8, 0x4B17u, 0xFFC91B1Cu }, {  8, 0x4444u, 0x03BBF800u },
    {  4, 0x7ADEu, 0x0147936Cu }, {  4, 0x740Cu, 0x040D6B40u },
};

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80026360(u32 a0, u32 a1, u32 a2, u32 a3)
{
    u32 dst = a0 + 0x168u + ((u32)(s32)pp_ld_s16(a0 + 0x188u) << 4);
    int i;
    for (i = 0; i < 8; i++) {
        u32 x = (u32)((s32)pp_ld_s16(a1 + 2u * i) - K[i].mic) << 10;
        s32 t = (s32)(x * K[i].inva + K[i].b);
        pp_st_u16(dst + 2u * i, (u16)((u32)(t >> 15) << 1));
    }
    pp_call_v(0x80027B44u, "iii", "gsm_synth_80027B44", 3, pp_ai(a0), pp_ai(a2), pp_ai(a3));
    pp_st_u16(a0 + 0x188u, (u16)(pp_ld_s16(a0 + 0x188u) ^ 1));
    /* void: v0 on return is leftover (the asm island does not set it; the oracle saw the
     * ROM's v0 differ from the island's), so no return value is modelled */
}

PPRet pp_thunk_func_80026360(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80026360(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_80026360 = { "func_80026360", 0x80026360u, "iiii", 'v', 32, pp_thunk_func_80026360, 'o' };
