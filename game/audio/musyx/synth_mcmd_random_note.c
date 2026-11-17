/*
 * synth_mcmd_random_note — SoundMacro command 0x17 (RNDNOTE): picks a random
 * note.
 *
 * The range is either absolute (two notes in the command) or relative to the
 * current note, clamped to 0..127; the detune is the command's value or a
 * random one from -100 to 100. The command is rewritten in place as a
 * SETNOTE with the result and executed by synth_mcmd_set_note().
 *
 * ROM: 0x80023564 (428 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_random_note(u32 state, u32 command);

u8 pp_synth_mcmd_random_note(u32 state, u32 command)
{
    {
        u8 low;
        u8 high;
        u8 temporary;
        s16 lower;
        s16 upper;
        u8 detune;
        u32 randomDetune;
        randomDetune = pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) & 255;
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) == 0)
            {
                low = (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8);
                high = (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24);
                if (low > high)
                    {
                        temporary = low;
                        low = high;
                        high = temporary;
                    }
            }
        else
            {
                lower = (s16)(pp_ld_u16(state + 80 /*MacroState.note50*/) - (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8));
                upper = (s16)(pp_ld_u16(state + 80 /*MacroState.note50*/) + (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24));
                low = (u8)(lower < 0 ? 0 : (lower > 127 ? 127 : (s32)lower));
                high = (u8)(upper < 0 ? 0 : (upper > 127 ? 127 : (s32)upper));
            }
        if (randomDetune)
            {
                detune = (u8)(pp_rem_s32((u16)pp_call_i(0x8001E790u, "", "sndRand", 0), 201) - 100);
            }
        else
            {
                detune = (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16);
            }
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u, (u32)((detune << 16) | 25 | ((low + pp_rem_s32((u16)pp_call_i(0x8001E790u, "", "sndRand", 0), high - low + 1)) * 256)));
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u, 0);
        (u8)pp_call_i(0x800225FCu, "ii", "synth_mcmd_set_note", 2, pp_ai(state), pp_ai(command));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_random_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_random_note(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_random_note = { "synth_mcmd_random_note", 0x80023564u, "ii", 'i', 8, pp_thunk_synth_mcmd_random_note, 'g' };
