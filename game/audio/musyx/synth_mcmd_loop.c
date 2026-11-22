/*
 * synth_mcmd_loop — SoundMacro command 0x05 (LOOP): jumps back to a step a
 * counted number of times.
 *
 * The loop counter (offset 0x68) is loaded on entry with the repeat count, a
 * random value below it, or 0xFFFF for an endless loop. Each pass decrements
 * it and jumps back to the given step. A loop can also end early on key-off
 * or when the hardware voice has finished, depending on the command's flags.
 *
 * ROM: 0x80021F84 (476 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u16 pp_sndRand(void);
u8 pp_hwIsActive(s32 index);

u8 pp_synth_mcmd_loop(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_loop(VoiceState *state, MacroCommand *command)
{
    u32 word0 = command->word0;
    u32 word1 = command->word1;
    int again;                     /* the original's label `skip`: the code that either ends the loop or jumps back */
    if (state->loop68 == 0) {
        if ((u8)(word0 >> 16) & 1)
            state->loop68 = (u16)pp_rem_s32((u16)pp_sndRand(), (u16)(word1 >> 16));
        else
            state->loop68 = (u16)(word1 >> 16);
        again = state->loop68 == 65535;
        if (!again)
            state->loop68 = (u16)(state->loop68 + 1);
    } else {
        again = state->loop68 == 65535;
    }
    if (!again) {
        state->loop68 = (u16)(state->loop68 - 1);
        again = state->loop68 != 0;
    }
    if (again) {
        if (((u8)(word0 >> 8) & 1) != 0 && !(state->flags & 0x40000000u) && (state->flags & 8))
            state->loop68 = 0;
        else if (((u8)(word0 >> 24) & 1) && !(state->flags & 32) && !(u8)pp_hwIsActive(state->identifier & 255))
            state->loop68 = 0;
        else
            state->current04 = state->command00 + (u32)(s32)(u16)word1 * 8u;
    }
    return 0;
}

PPRet pp_thunk_synth_mcmd_loop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_loop((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_loop = { "synth_mcmd_loop", 0x80021F84u, "ii", 'i', 8, pp_thunk_synth_mcmd_loop, 'g' };
