/*
 * synth_mcmd_add_age_count — SoundMacro command 0x30 (ADD_AGECOUNT): adds a
 * signed 16-bit value to the voice's age counter (offset 0x28, kept shifted
 * left by 15), clamping it to 0..65535.
 *
 * ROM: 0x800223D0 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

u8 pp_synth_mcmd_add_age_count(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_add_age_count(VoiceState *state, MacroCommand *command)
{
    s32 delta;
    u32 parameter;
    s32 value;
    parameter = command->word0;
    delta = (s16)(parameter >> 16);
    value = (s32)((state->age28 >> 15) + (u32)delta);
    if (value < 0) {
        state->age28 = 0;
    } else if (value > 65535) {
        state->age28 = 2147450880;
    } else {
        state->age28 = (u32)value << 15;
    }
    return 0;
}
