/*
 * osAiSetFrequency — libultra osAiSetFrequency, programs the audio interface sample rate.
 *
 * Computes dacRate = round(osViClock / frequency) (single precision, the unsigned
 * frequency converted through float; osViClock is the word at 0x8002C368) and returns -1
 * without writing anything when dacRate is below 0x84. Otherwise bitRate is dacRate / 66
 * capped at 16; AI_DACRATE (0xA4500010) is set to dacRate - 1 and AI_BITRATE
 * (0xA4500014) to bitRate - 1, and it returns osViClock / dacRate, the actual rate.
 * In the port the two registers are the host variables gc_ai_dacrate and gc_ai_bitrate.
 *
 * ROM: 0x8000BF00 (324 bytes)
 * Native: the clock word is gAudioDmaBufferPtr (osViClock); the two AI registers are host variables of the platform layer, outside the model.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u32 gc_ai_dacrate = 0, gc_ai_bitrate = 0;   /* host AI_DACRATE / AI_BITRATE */

/* Reports the two AI register stores to the validation oracle's MMIO log (oracle.c
 * defines the real function); a no-op in every other build. */
__attribute__((weak)) void pp_mmio_note(u32 vaddr, u32 v) { (void)vaddr; (void)v; }

/* Programs the audio sample rate: the DAC rate is round(clock / frequency) (single precision, frequency read as unsigned); below 0x84 nothing is set and -1 is returned. */
s32 pp_osAiSetFrequency(u32 frequency)
{
    s32 clock = gAudioDmaBufferPtr;
    f32 ff = (f32)(s32)frequency, f, q;
    u32 dac, bit;
    if ((s32)frequency < 0)
        ff = ff + 4294967296.0f;
    q = (f32)clock / ff;
    f = q + 0.5f;
    dac = pp_f2i_u32(f);
    if (dac < 0x84)
        return -1;
    bit = (dac / 66) & 0xFF;
    if ((s32)bit > 16)
        bit = 16;
    gc_ai_dacrate = dac - 1;
    pp_mmio_note(0xA4500010u, gc_ai_dacrate);   /* AI_DACRATE */
    gc_ai_bitrate = bit - 1;
    pp_mmio_note(0xA4500014u, gc_ai_bitrate);   /* AI_BITRATE */
    return gAudioDmaBufferPtr / (s32)dac;
}

PPRet pp_thunk_osAiSetFrequency(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_osAiSetFrequency(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_osAiSetFrequency = { "osAiSetFrequency", 0x8000BF00u, "i", 'i', 32, pp_thunk_osAiSetFrequency, 'o' };
