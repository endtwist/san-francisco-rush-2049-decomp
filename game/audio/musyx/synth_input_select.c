/*
 * synth_input_select — MusyX synth: adds a controller source to a voice's
 * input definition.
 *
 * Used by the SoundMacro *_SELECT commands. `flag` is the bit in the voice's
 * flags that marks the input as customised: the first command after the flag
 * is clear (or any command with combine mode 0) empties the definition and
 * sets it. A source (translated controller number, combine mode, scale =
 * percent * 256 / 100) is then appended if fewer than 4 are present.
 *
 * ROM: 0x80023754 (196 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_audio_types.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
u8 pp_inpTranslateExCtrl(u8 controller);

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);

/* synth_input_select @ 0x80023754: appends a controller source to a control input of the voice. `flag` is the bit of the voice's flags that marks
 * the input as customised: the first command after the flag is clear (or any command with combine mode 0) empties the input and sets the flag. */
void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag)
{
    u8 combination;
    u8 index;
    combination = (u8)command->word1;
    if (!(state->flags & flag) || combination == 0) {
        state->flags = state->flags | flag;
        control->count = 0;
    }
    if (control->count < 4) {
        index = control->count++;
        control->source[NAT_IDX(index, 4)].controller = (u8)pp_inpTranslateExCtrl((u8)(command->word0 >> 8));
        control->source[index].combine = combination;
        control->source[index].scale = (s16)pp_div_s32((s16)(command->word0 >> 16) * 256, 100);
    }
}

/* the control block as bytes of the image <-> the native struct (harness glue) */
static void control_in(ControlInput *dst, u32 n64)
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

static void control_out(const ControlInput *src, u32 n64)
{
    u8 b[17];
    s32 k;
    for (k = 0; k < 4; k++) {
        b[4 * k] = src->source[k].controller;
        b[4 * k + 1] = src->source[k].combine;
        b[4 * k + 2] = (u8)((u16)src->source[k].scale >> 8);
        b[4 * k + 3] = (u8)src->source[k].scale;
    }
    b[16] = src->count;
    nat_bytes_out(b, n64, sizeof b);
}

PPRet pp_thunk_synth_input_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ControlInput control;
    control_in(&control, a[1].v.i);
    pp_synth_input_select((VoiceState *)nat_ptr(a[0].v.i), &control, (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[2].v.i), a[3].v.i);
    control_out(&control, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_input_select = { "synth_input_select", 0x80023754u, "iiii", 'v', 32, pp_thunk_synth_input_select, 'g' };
