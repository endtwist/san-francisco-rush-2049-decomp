/*
 * text_pulse_update — frame callback that animates the pulsing text colour.
 *
 * Adds the frame time (0x8002EB94) to 0x80118E30 and turns it into a triangle wave between 0 and 1 stored in 0x8017A630 (read by text_color_set mode 22).
 *
 * ROM: 0x800947F0 (152 bytes)
 * Native: the phase text_pulse_phase, the amount text_pulse and the frame time tick_dt are globals of native/types.h; the intermediate stores of the amount are one local.
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_text_pulse_update(void);

void pp_text_pulse_update(void)
{
    f32 u;
    text_pulse_phase = text_pulse_phase + tick_dt;
    u = text_pulse_phase + text_pulse_phase;
    u = u - (f32)pp_f2i_s32(u);
    if (u > 0.5f)
        u = 1.0f - u;
    text_pulse = u + u;
}

PPRet pp_thunk_text_pulse_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_pulse_update();
    return r;
}
const PPPortInfo pp_info_text_pulse_update = { "text_pulse_update", 0x800947F0u, "", 'v', 32, pp_thunk_text_pulse_update, 'g' };
