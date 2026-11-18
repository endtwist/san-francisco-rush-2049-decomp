/*
 * synth_portamento_apply — MusyX synth: applies note gliding to a pitch.
 *
 * If the voice's glide flag (0x800) is set and the glide has time left,
 * moves the glide's current pitch (offset 0x94) toward `target` by a share
 * proportional to the tick step over the remaining time (offsets 0x8C to
 * 0x90) and returns it; once it reaches the target the target itself is
 * returned. Without the flag the target is returned unchanged.
 *
 * ROM: 0x80019AD4 (272 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_synth_portamento_apply(u32 state, u32 target);

u32 pp_synth_portamento_apply(u32 state, u32 target)
{
    {
        s32 duration;
        u32 previous;
        u32 start;
        u32 end;
        if (pp_ld_u32(state + 36 /*RampState.flags24*/) & 2048)
            {
                end = pp_ld_u32(state + 144 /*RampState.end90*/);
                start = pp_ld_u32(state + 140 /*RampState.start8C*/);
                duration = (s32)((end - start) >> 8);
                if (duration > 0)
                    {
                        previous = pp_ld_u32(state + 148 /*RampState.current94*/);
                        ({ u32 _t1 = state + 148 /*RampState.current94*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)pp_div_s32((s32)(LD(ticks_04BE90) * (u32)((s32)(target - pp_ld_u32(state + 148 /*RampState.current94*/)) >> 8)), duration)); });
                        if ((previous < target && pp_ld_u32(state + 148 /*RampState.current94*/) < target) || (previous > target && pp_ld_u32(state + 148 /*RampState.current94*/) > target))
                            {
                                target = pp_ld_u32(state + 148 /*RampState.current94*/);
                                pp_st_u32(state + 140 /*RampState.start8C*/, start + LD(ticks_04BE90));
                            }
                        else
                            {
                                pp_st_u32(state + 140 /*RampState.start8C*/, end);
                            }
                    }
            }
        return target;
    }
}

PPRet pp_thunk_synth_portamento_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_portamento_apply(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_portamento_apply = { "synth_portamento_apply", 0x80019AD4u, "ii", 'i', 32, pp_thunk_synth_portamento_apply, 'g' };
