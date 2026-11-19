/*
 * synth_input_eval — MusyX synth: evaluates one controller input definition
 * for a voice.
 *
 * A definition holds up to 4 sources of 4 bytes {controller, combine mode,
 * scale (s16)}. Each source reads its controller (a MIDI controller of the
 * voice's channel and set, or LFO 160 or 161) as a 14-bit value, multiplies
 * it by scale / 256 and merges it with the running value: mode 0 replaces, 1
 * adds, 2 multiplies. The centred controllers (1, 10, 128, 131, 132 and the
 * LFOs) are handled as signed values around 8192 and clamped to -8192..8191;
 * the others are clamped to 0x3FFF. Returns the result as 0..0x3FFF.
 *
 * ROM: 0x80021150 (728 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"
#include "rom_calls.h"

/* a control input of a voice: up to four sources (controller, how it combines with the value so far, scale in 1/256) and their count;
 * 18 bytes in the voice record (VoiceState.inputN_*), a native struct here */
typedef struct ControlSource {
    u8 controller;
    u8 combine;
    s16 scale;
} ControlSource;

typedef struct ControlInput {
    ControlSource source[4];
    u8 count;
} ControlInput;

u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);

/* synth_input_eval @ 0x80021150: evaluates the sources of `input` in order into one 14-bit value */
u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input)
{
    u32 i;
    u32 value;
    u8 controller;
    s32 tmp;
    s32 combined = 0;
    for (value = 0, i = 0; i < input->count; ++i) {
        controller = input->source[NAT_IDX(i, 4)].controller;
        if (controller == 128 || controller == 1 || controller == 10 || controller == 160 || controller == 161 || controller == 131 || controller == 132) {
            /* bipolar controllers: centred on 8192 */
            switch ((s32)controller) {
            case 160:
                tmp = voice->lfo170;
                tmp = tmp + tmp;
                break;
            case 161:
                tmp = voice->lfo17C;
                tmp = tmp + tmp;
                break;
            default:
                tmp = (u16)inpGetMidiCtrl(controller, voice->channel, voice->set) - 8192;
                break;
            }
            tmp = (s32)((u32)(s32)input->source[i].scale * (u32)tmp) >> 8;
            tmp = tmp < -8192 ? -8192 : (tmp > 8191 ? 8191 : tmp);
            switch ((s32)input->source[i].combine) {
            case 0:
                combined = tmp;
                break;
            case 1:
                combined = (s32)(value + (u32)tmp - 8192);
                combined = combined < -8192 ? -8192 : (combined > 8191 ? 8191 : combined);
                break;
            case 2:
                combined = (s32)((value - 8192) * (u32)tmp) >> 13;
                combined = combined < -8192 ? -8192 : (combined > 8191 ? 8191 : combined);
                break;
            }
            value = (u32)(combined + 8192);
        } else {
            tmp = (u16)inpGetMidiCtrl(controller, voice->channel, voice->set);
            tmp = (s32)((u32)(s32)input->source[i].scale * (u32)tmp) >> 8;
            if (tmp > 16383)
                tmp = 16383;
            switch ((s32)input->source[i].combine) {
            case 0:
                value = (u32)tmp;
                break;
            case 1:
                value = value + (u32)tmp;
                value = value > 16383 ? (u32)16383 : value;
                break;
            case 2:
                value = (value * (u32)tmp) >> 14;
                value = value > 16383 ? (u32)16383 : value;
                break;
            }
        }
    }
    return (u16)value;
}

/* the harness hands the input block over as bytes of the image: made into the native struct here */
static void control_input_in(ControlInput *dst, u32 n64)
{
    u8 b[17];
    s32 k;
    nat_bytes_in(b, n64, sizeof b);
    memset(dst, 0, sizeof *dst);
    for (k = 0; k < 4; k++) {
        dst->source[k].controller = b[4 * k];
        dst->source[k].combine = b[4 * k + 1];
        dst->source[k].scale = (s16)(((u32)b[4 * k + 2] << 8) | b[4 * k + 3]);
    }
    dst->count = b[16];
}

PPRet pp_thunk_synth_input_eval(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ControlInput input;
    control_input_in(&input, a[1].v.i);
    r.i = pp_synth_input_eval((VoiceState *)nat_ptr(a[0].v.i), &input);
    return r;
}
const PPPortInfo pp_info_synth_input_eval = { "synth_input_eval", 0x80021150u, "ii", 'i', 16, pp_thunk_synth_input_eval, 'g' };
