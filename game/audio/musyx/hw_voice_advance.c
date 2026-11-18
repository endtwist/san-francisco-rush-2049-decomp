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
#include "rom_calls.h"
#include "records.h"

void pp_hw_voice_advance(u32 audio, u16 samples);

void pp_hw_voice_advance(u32 audio, u16 samples)
{
    {
        f64 increment;
        f64 loop_end;
        increment = (f64)(LDR(heap_8010FC80_3328, audio, rate) * samples) * 0.000244140625;
        if (LDR(heap_8010FC80_3328, audio, loop_length) != 0 && (LDR(heap_8010FC80_3328, audio, held) != 0 || LDR(heap_8010FC80_3328, audio, stop_loop) == 0) && f64_trunc_u32(LDR(heap_8010FC80_3328, audio, position)) <= (f64)(LDR(heap_8010FC80_3328, audio, loop_start) + LDR(heap_8010FC80_3328, audio, loop_length)))
            {
                loop_end = (f64)(LDR(heap_8010FC80_3328, audio, loop_start) + LDR(heap_8010FC80_3328, audio, loop_length));
                if (LDR(heap_8010FC80_3328, audio, position) + increment < loop_end)
                    {
                        STR(heap_8010FC80_3328, audio, position, LDR(heap_8010FC80_3328, audio, position) + increment);
                    }
                else
                    {
                        increment = increment - (loop_end - LDR(heap_8010FC80_3328, audio, position));
                        increment = increment - f64_trunc_u32(increment / (f64)LDR(heap_8010FC80_3328, audio, loop_length)) * (f64)LDR(heap_8010FC80_3328, audio, loop_length);
                        STR(heap_8010FC80_3328, audio, position, (f64)LDR(heap_8010FC80_3328, audio, loop_start) + increment);
                    }
            }
        else
            {
                if (LDR(heap_8010FC80_3328, audio, position) + increment >= (f64)LDR(heap_8010FC80_3328, audio, length))
                    {
                        STR(heap_8010FC80_3328, audio, position, (f64)(LDR(heap_8010FC80_3328, audio, length) - 1));
                    }
                else
                    {
                        STR(heap_8010FC80_3328, audio, position, LDR(heap_8010FC80_3328, audio, position) + increment);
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
