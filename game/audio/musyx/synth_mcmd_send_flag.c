/*
 * synth_mcmd_send_flag — SoundMacro command 0x32 (SEND_FLAG): stores a value
 * in the global flag table at 0x8004BE98 (u16 per flag id).
 *
 * ROM: 0x800225AC (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command)
{
    arr_8004BE98[NAT_IDX((u8)(command->word0 >> 8), 16)].word = (s16)(u8)(command->word0 >> 16);
    return 0;
}

PPRet pp_thunk_synth_mcmd_send_flag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_send_flag((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_send_flag = { "synth_mcmd_send_flag", 0x800225ACu, "ii", 'i', 8, pp_thunk_synth_mcmd_send_flag, 'g' };
