/*
 * hw_voice_advance — MusyX hardware layer: moves a voice's play position
 * forward by one subframe.
 *
 * The position (a double at offset 8) advances by pitch step * samples /
 * 4096. A looping voice (non-zero loop length) that is held, or has no tail
 * after the loop, wraps back into the loop when it passes the loop end.
 * Anything else stops at the last sample (length - 1).
 *
 * ROM: 0x80011D74 (492 bytes)
 */
#include "pp_rt.h"

void pp_hw_voice_advance(u32 audio, u16 samples);

void pp_hw_voice_advance(u32 audio, u16 samples)
{
    {
        f64 increment;
        f64 loop_end;
        increment = (f64)(pp_ld_u16(audio + 4 /*AudioState.rate*/) * samples) * 0.000244140625;
        if (pp_ld_u32(audio + 56 /*AudioState.loop_length*/) != 0 && (pp_ld_u8(audio + 1 /*AudioState.held*/) != 0 || pp_ld_u32(audio + 60 /*AudioState.stop_loop*/) == 0) && pp_call_d(0x8001E688u, "d", "f64_trunc_u32", 1, pp_ad(pp_ld_f64(audio + 8 /*AudioState.position*/))) <= (f64)(pp_ld_u32(audio + 52 /*AudioState.loop_start*/) + pp_ld_u32(audio + 56 /*AudioState.loop_length*/)))
            {
                loop_end = (f64)(pp_ld_u32(audio + 52 /*AudioState.loop_start*/) + pp_ld_u32(audio + 56 /*AudioState.loop_length*/));
                if (pp_ld_f64(audio + 8 /*AudioState.position*/) + increment < loop_end)
                    {
                        pp_st_f64(audio + 8 /*AudioState.position*/, pp_ld_f64(audio + 8 /*AudioState.position*/) + increment);
                    }
                else
                    {
                        increment = increment - (loop_end - pp_ld_f64(audio + 8 /*AudioState.position*/));
                        increment = increment - pp_call_d(0x8001E688u, "d", "f64_trunc_u32", 1, pp_ad(increment / (f64)pp_ld_u32(audio + 56 /*AudioState.loop_length*/))) * (f64)pp_ld_u32(audio + 56 /*AudioState.loop_length*/);
                        pp_st_f64(audio + 8 /*AudioState.position*/, (f64)pp_ld_u32(audio + 52 /*AudioState.loop_start*/) + increment);
                    }
            }
        else
            {
                if (pp_ld_f64(audio + 8 /*AudioState.position*/) + increment >= (f64)pp_ld_u32(audio + 48 /*AudioState.length*/))
                    {
                        pp_st_f64(audio + 8 /*AudioState.position*/, (f64)(pp_ld_u32(audio + 48 /*AudioState.length*/) - 1));
                    }
                else
                    {
                        pp_st_f64(audio + 8 /*AudioState.position*/, pp_ld_f64(audio + 8 /*AudioState.position*/) + increment);
                    }
            }
    }
}

PPRet pp_thunk_hw_voice_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_advance(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_advance = { "hw_voice_advance", 0x80011D74u, "ii", 'v', 32, pp_thunk_hw_voice_advance, 'g' };
