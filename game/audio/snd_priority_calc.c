/*
 * snd_priority_calc — computes the sort priority of a sound node.
 *
 * Starts from the node's byte +27 and adds (1.0 - level at +36) * 80, rounded.
 * If the byte at +25 is set it then adds 8. Otherwise, if +27 is nonzero, the
 * start time (+32) is not negative and the state (+16) is 2, it adds the time
 * since the start in quarter units of the sound clock (clock, 0x80152748, which
 * wraps at 14400.0). sound_frame_update stores the result at +28 as the key of
 * the priority tree.
 *
 * ROM: 0x80098710 (216 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

static f32 pp_clock_elapsed_scaled(f32 arg0, f32 arg1);
s32 pp_snd_priority_calc(u32 record);

/* Time since arg0 on the sound clock (wraps at 14400.0), divided by arg1 (ROM 0x800986DC). */
static
f32 pp_clock_elapsed_scaled(f32 arg0, f32 arg1)
{
    {
        f32 var_f2;
        var_f2 = LD(st_clock);
        if (LD(st_clock) < arg0)
            {
                var_f2 = LD(st_clock) + 1.44e4f;
            }
        return (var_f2 - arg0) / arg1;
    }
}

s32 pp_snd_priority_calc(u32 record)
{
    {
        s32 result;
        result = pp_ld_u8(record + 27 /*Record.value*/);
        result = pp_f2i_s32((f32)result + (1.0f - LDR(heap_800992AC_5440, record, pos_x)) * 8.0e1f);
        if (LDR(heap_800992AC_5440, record, looped))
            {
                result = result + 8;
            }
        else
            if (pp_ld_u8(record + 27 /*Record.value*/) && LDR(heap_800992AC_5440, record, start) >= 0.0f && pp_ld_s32(record + 16 /*Record.kind*/) == 2)
                {
                    result = (s32)((f32)result + pp_clock_elapsed_scaled(LDR(heap_800992AC_5440, record, start), 0.25f));
                }
        return result;
    }
}

PPRet pp_thunk_snd_priority_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_calc(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_priority_calc = { "snd_priority_calc", 0x80098710u, "i", 'i', 32, pp_thunk_snd_priority_calc, 'g' };
