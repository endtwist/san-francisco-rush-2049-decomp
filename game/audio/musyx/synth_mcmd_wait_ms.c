/*
 * synth_mcmd_wait_ms — SoundMacro command 0x07 (WAIT_MS): marks the
 * command's time as milliseconds and runs synth_mcmd_wait().
 *
 * ROM: 0x80021B9C (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u8 pp_synth_mcmd_wait(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_wait_ms(VoiceState *state, cmd_t *command);

/* Byte 6 of the command (bits 8 to 15 of its second word) is the "milliseconds" option of WAIT. */
u8 pp_synth_mcmd_wait_ms(VoiceState *state, cmd_t *command)
{
    command->unk_4 = (command->unk_4 & 0xFFFF00FFu) | 0x00000100u;
    return (u8)pp_synth_mcmd_wait(state, command);
}

PPRet pp_thunk_synth_mcmd_wait_ms(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_wait_ms((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_wait_ms = { "synth_mcmd_wait_ms", 0x80021B9Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_wait_ms, 'g' };
