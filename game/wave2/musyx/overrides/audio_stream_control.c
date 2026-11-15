/* gamecore/wave2/musyx/overrides/audio_stream_control.c — HAND decompilation (wave 2, batch musyx).
 *   function : audio_stream_control   ROM addr 0x80095B10   size 236
 *   why      : the only candidate (src/game/game.c draft) describes a different function
 *              (a 4-entry stream-state switch); it FAILed on the first real entry captures
 *              (3 and 35 bytes). Written from the disassembly.
 *   what     : (handle a0, f32 value passed in a1 as raw bits — o32 int,float). Looks up the
 *              24-byte record (handle & 0xFF) in the table at *0x80144C48; if its id matches,
 *              asks func_800956BC for a live voice: found -> voice->+0x14 = value; else takes
 *              the free node at list 0x80146138 (+0xC), clears byte 9, unlinks it
 *              (func_8009211C), fills it (state 3, -2.0f at +0x10/+0x18/+0x1C, value at
 *              +0x14, record pointer at +0xC) and starts it with audio_fade_control (IPA s4).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_audio_stream_control(s32 handle, u32 value_bits)
{
    u32 idx, rec, v, node;
    if (handle == -1)
        return;
    idx = (u32)(handle & 0xFF) * 24u;
    rec = pp_ld_u32(0x80144C48u) + idx;
    if (pp_ld_s32(rec + 8) != handle)
        return;
    v = pp_call_i(0x800956BCu, "i", "func_800956BC", 1, pp_ai(rec));
    if (v != 0) {
        pp_st_u32(v + 0x14, value_bits);
        return;
    }
    node = pp_ld_u32(0x80146138u + 0xC);
    pp_st_u8(node + 9, 0);
    pp_call_i(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai(0x80146138u), pp_ai(node));
    pp_st_u8(node + 8, 3);
    pp_st_u32(node + 0x10, 0xC0000000u);                       /* -2.0f */
    pp_st_u32(node + 0xC, idx + pp_ld_u32(0x80144C48u));
    pp_st_u32(node + 0x18, 0xC0000000u);
    pp_st_u32(node + 0x1C, 0xC0000000u);
    pp_st_u32(node + 0x14, value_bits);
    /* audio_fade_control is IPA: its parameter is s4 (ipa_maps.txt "800953CC s4") */
    pp_call_v(0x800953CCu, "i", "audio_fade_control", 1, pp_ai(node));
}

PPRet pp_thunk_audio_stream_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_stream_control((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_audio_stream_control = { "audio_stream_control", 0x80095B10u, "ii", 'v', 32, pp_thunk_audio_stream_control, 'o' };
