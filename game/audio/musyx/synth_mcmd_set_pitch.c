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

u8 pp_synth_mcmd_set_pitch(u32 state, u32 command);

u8 pp_synth_mcmd_set_pitch(u32 state, u32 command)
{
    {
        u32 f;
        u32 of;
        u32 i;
        u32 frq;
        u32 ofrq;
        u32 no;
        u32 cursor;
        frq = (u16)(pp_ld_u32(command + 0 /*PitchCommand.word*/ + 0 * 4u) >> 8);
        ofrq = pp_ld_u32(state + 92 /*PitchState.sample5C*/) & 16777215;
        if (ofrq == frq)
            {
                pp_st_u16(state + 80 /*PitchState.note50*/, (u8)(pp_ld_u32(state + 92 /*PitchState.sample5C*/) >> 24));
                pp_st_s8(state + 192 /*PitchState.detuneC0*/, 0);
            }
        else
            if (ofrq < frq)
                {
                    f = pp_div_u32(frq << 12, ofrq);
                    of = f >> 12;
                    for (no = 0; no < 11; no++)
                        {
                            if (of < (u32)(1 << ((no + 1) & 31)))
                                {
                                    break;
                                }
                        }
                    f = pp_div_u32(f, (u32)(1 << (no & 31)));
                    cursor = 2147669110u;
                    for (i = 11; ; i--, ({ u32 _o = cursor; cursor -= 2u; _o; }))
                        {
                            if (f > pp_ld_u16(cursor))
                                {
                                    break;
                                }
                        }
                    pp_st_u16(state + 80 /*PitchState.note50*/, (u16)((u8)(pp_ld_u32(state + 92 /*PitchState.sample5C*/) >> 24) + no * 12 + i));
                    pp_st_s8(state + 192 /*PitchState.detuneC0*/, (s8)pp_div_u32((f - pp_ld_u16(cursor)) * 100, (u32)(pp_ld_u16(cursor + 1 * 2u) - pp_ld_u16(cursor))));
                }
            else
                {
                    f = pp_div_u32(ofrq << 12, frq);
                    of = f >> 12;
                    for (no = 0; no < 11; no++)
                        {
                            if (of < (u32)(1 << ((no + 1) & 31)))
                                {
                                    break;
                                }
                        }
                    f = pp_div_u32(f, (u32)(1 << (no & 31)));
                    cursor = 2147669110u;
                    for (i = 11; ; i--, ({ u32 _o = cursor; cursor -= 2u; _o; }))
                        {
                            if (f > pp_ld_u16(cursor))
                                {
                                    break;
                                }
                        }
                    pp_st_u16(state + 80 /*PitchState.note50*/, (u16)((u8)(pp_ld_u32(state + 92 /*PitchState.sample5C*/) >> 24) - no * 12 - i));
                    pp_st_s8(state + 192 /*PitchState.detuneC0*/, (s8)-(s8)pp_div_u32((f - pp_ld_u16(cursor)) * 100, (u32)(pp_ld_u16(cursor + 1 * 2u) - pp_ld_u16(cursor))));
                }
        pp_st_u32(state + 36 /*PitchState.flags24*/, pp_ld_u32(state + 36 /*PitchState.flags24*/) | 256);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_pitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_pitch(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_pitch = { "synth_mcmd_set_pitch", 0x80022CD4u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_pitch, 'g' };
