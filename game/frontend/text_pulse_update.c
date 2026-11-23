/*
 * text_pulse_update — frame callback that animates the pulsing text colour.
 *
 * Adds the frame time (tick_dt) to text_pulse_phase and turns it into a triangle wave between 0 and 1 stored in text_pulse (read by text_color_set
 * mode 22).
 *
 * ROM: 0x800947F0 (152 bytes)
 */
#include "native/types.h"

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
