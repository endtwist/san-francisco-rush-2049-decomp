/*
 * synth_volume_ramp_start — MusyX synth: starts a voice volume ramp for the
 * ENVELOPE and FADE_IN commands.
 *
 * The duration (command time in ticks or milliseconds) goes to offset 0xB4.
 * The target is scale * volume / 128 plus an offset, limited to 0x7F0000 and
 * passed through the command's curve; the per-millisecond step (offset 0x84)
 * is (target - start) / milliseconds. The voice volume is set to `start` and
 * flag 0x20000 marks the ramp as running.
 *
 * ROM: 0x800233B0 (368 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_volume_ramp_start(u32 state, u32 command, u32 start);

u8 pp_synth_volume_ramp_start(u32 state, u32 command, u32 start)
{
    {
        u32 target;
        s32 milliseconds;
        u16 curve;
        pp_st_u32(state + 180 /*MacroState.timeB4*/, (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16));
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) & 1)
            {
                pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(state + 180 /*MacroState.timeB4*/));
            }
        else
            {
                pp_call_v(0x8001E940u, "ii", "sndConvertTicks", 2, pp_ai(state + 180 /*MacroState.timeB4*/), pp_ai(state));
            }
        milliseconds = (s32)pp_call_i(0x8001E9A0u, "i", "sndConvert2Ms", 1, pp_ai(pp_ld_u32(state + 180 /*MacroState.timeB4*/)));
        if (milliseconds == 0)
            milliseconds = 1;
        target = ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) * pp_ld_u32(state + 48 /*MacroState.volume30*/)) >> 7;
        target = target + (u32)((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) << 16);
        if (target > 8323072)
            target = 8323072;
        curve = (u16)(((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) << 8) | (u8)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u));
        target = pp_call_i(0x8002321Cu, "ii", "synth_volume_curve", 2, pp_ai(target), pp_ai(curve));
        pp_st_u32(state + 136 /*MacroState.target88*/, target);
        pp_st_s32(state + 132 /*MacroState.delta84*/, pp_div_s32((s32)(target - start), milliseconds));
        pp_st_u32(state + 48 /*MacroState.volume30*/, start);
        pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 131072);
        return 0;
    }
}

PPRet pp_thunk_synth_volume_ramp_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_volume_ramp_start(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_volume_ramp_start = { "synth_volume_ramp_start", 0x800233B0u, "iii", 'i', 8, pp_thunk_synth_volume_ramp_start, 'g' };
