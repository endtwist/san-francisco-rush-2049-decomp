/* gamecore/wave2/musyx/overrides/osAiSetFrequency.c — HAND decompilation (libultra, AI).
 *   function : osAiSetFrequency   ROM addr 0x8000BF00   size 0x144
 *   why      : the first stub the boot reaches once the MusyX start-up runs (func_80010840 ->
 *              func_80010C68 -> osAiSetFrequency(22047), docs/063 sec. 11). Written from the
 *              disassembly (tools/playable/mdis.py 0x8000BF00 fn).
 *   what     : f = (f32)osViClock (s32 0x8002C368) / (f32)(u32)freq + 0.5f (single precision; the
 *              unsigned freq is cvt.s.w + 2^32 when negative); dacRate = IDO float->unsigned of f
 *              (round-to-zero, pp_f2i_u32); dacRate < 0x84 -> return -1 (nothing written);
 *              bitRate = (u8)(dacRate / 66), at most 16; AI_DACRATE (0xA4500010) = dacRate - 1,
 *              AI_BITRATE (0xA4500014) = bitRate - 1; return osViClock / dacRate (signed div).
 *   host     : class h for the two AI registers only: they go to host variables (the host AI is
 *              the mixer + CoreAudio output, docs/063 sec. 5; mipsi drops KSEG1 stores, so the
 *              oracle compares the return value and RDRAM, which the ROM leaves unchanged).
 */
#include "pp_rt.h"

u32 gc_ai_dacrate = 0, gc_ai_bitrate = 0;   /* host AI_DACRATE / AI_BITRATE */

/* oracle hook (batch 16 lane A, docs/119): the ROM's two AI register stores, reported to the evidence
 * oracle's mmiolog= (gamecore/ported/rt/oracle.c defines the strong symbol); a no-op everywhere else */
__attribute__((weak)) void pp_mmio_note(u32 vaddr, u32 v) { (void)vaddr; (void)v; }

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
s32 pp_osAiSetFrequency(u32 frequency)
{
    s32 clock = pp_ld_s32(0x8002C368u);
    f32 ff = (f32)(s32)frequency, f, q;
    u32 dac, bit;
    if ((s32)frequency < 0)
        ff = ff + 4294967296.0f;
    q = (f32)clock / ff;
    f = q + 0.5f;
    dac = pp_f2i_u32((f64)f);
    if (dac < 0x84)
        return -1;
    bit = (dac / 66) & 0xFF;
    if ((s32)bit > 16)
        bit = 16;
    gc_ai_dacrate = dac - 1;
    pp_mmio_note(0xA4500010u, gc_ai_dacrate);   /* AI_DACRATE */
    gc_ai_bitrate = bit - 1;
    pp_mmio_note(0xA4500014u, gc_ai_bitrate);   /* AI_BITRATE */
    return (s32)(pp_ld_s32(0x8002C368u) / (s32)dac);
}

PPRet pp_thunk_osAiSetFrequency(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_osAiSetFrequency(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_osAiSetFrequency = { "osAiSetFrequency", 0x8000BF00u, "i", 'i', 32, pp_thunk_osAiSetFrequency, 'o' };
