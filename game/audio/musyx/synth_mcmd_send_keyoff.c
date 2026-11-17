/*
 * synth_mcmd_send_keyoff — SoundMacro command 0x09 (SENDKEYOFF): keys off
 * other voices.
 *
 * For every voice whose identifier equals the command's macro id combined
 * with the key (the command's offset plus this voice's base key), calls
 * macSetExternalKeyoff().
 *
 * ROM: 0x80022324 (172 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_send_keyoff(u32 voice, u32 command);

u8 pp_synth_mcmd_send_keyoff(u32 voice, u32 command)
{
    {
        u32 i;
        u32 id;
        id = (((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 8) & 255) + pp_ld_u16(voice + 78 /*VoiceState.keyGroup4E*/)) << 8;
        id = id | ((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 16) << 16);
        for (i = 0; i < pp_ld_u8(0x8004FA18u); ++i)
            {
                if ((id | i) == pp_ld_u32(0x8004BEB8u + i * 416u + 96 /*VoiceState.id60*/))
                    {
                        (s32)pp_call_i(0x80021700u, "i", "macSetExternalKeyoff", 1, pp_ai(id | i));
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_send_keyoff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_send_keyoff(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_send_keyoff = { "synth_mcmd_send_keyoff", 0x80022324u, "ii", 'i', 8, pp_thunk_synth_mcmd_send_keyoff, 'g' };
