/*
 * synth_mcmd_set_pitch — SoundMacro command 0x1F (SETPITCH): sets the pitch
 * from a target frequency.
 *
 * Compares the command's frequency with the sample's root frequency (offset
 * 92) and finds the note (root key plus or minus whole octaves and
 * semitones) and detune in cents that give that ratio, using the semitone
 * ratio table. Sets flag 0x100.
 *
 * ROM: 0x80022CD4 (592 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

u8 pp_synth_mcmd_set_pitch(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_pitch(VoiceState *state, MacroCommand *command)
{
    u32 f;
    u32 of;
    u32 i;
    u32 frq;
    u32 ofrq;
    u32 no;
    frq = (u16)(command->word0 >> 8);
    ofrq = state->sample5C & 16777215;
    if (ofrq == frq) {
        state->key = (u8)(state->sample5C >> 24);
        state->cents = 0;
    } else {
        /* the ratio of the two frequencies is split into octaves (`no`) and a semitone step (`i`) of synth_pitch_ratio, searched downwards from entry 11 */
        int up = ofrq < frq;
        f = up ? pp_div_u32(frq << 12, ofrq) : pp_div_u32(ofrq << 12, frq);
        of = f >> 12;
        for (no = 0; no < 11; no++) {
            if (of < (u32)(1 << ((no + 1) & 31)))
                break;
        }
        f = pp_div_u32(f, (u32)(1 << (no & 31)));
        for (i = 11; ; i--) {
            if (f > synth_pitch_ratio[NAT_IDX(i, 13)])
                break;
        }
        {
            u32 low = synth_pitch_ratio[NAT_IDX(i, 13)];
            u32 step = pp_div_u32((f - low) * 100, (u32)(synth_pitch_ratio[NAT_IDX(i + 1, 13)] - low));
            if (up) {
                state->key = (u16)((u8)(state->sample5C >> 24) + no * 12 + i);
                state->cents = (s8)step;
            } else {
                state->key = (u16)((u8)(state->sample5C >> 24) - no * 12 - i);
                state->cents = (s8)-(s8)step;
            }
        }
    }
    state->flags = state->flags | 256;
    return 0;
}

PPRet pp_thunk_synth_mcmd_set_pitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_pitch((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_pitch = { "synth_mcmd_set_pitch", 0x80022CD4u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_pitch, 'g' };
