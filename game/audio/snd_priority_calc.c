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
#include "native/types.h"
#include "native/nat.h"

s32 pp_snd_priority_calc(heap_800992AC_5440 *record);

/* Time since `start` on the sound clock (wraps at 14400.0), divided by `divisor` (ROM 0x800986DC). */
static f32 clock_elapsed_scaled(f32 start, f32 divisor)
{
    f32 now = clock;
    if (clock < start)
        now = clock + 1.44e4f;
    return (now - start) / divisor;
}

s32 pp_snd_priority_calc(heap_800992AC_5440 *record)
{
    s32 result;
    result = record->unk_1b;
    result = pp_f2i_s32((f32)result + (1.0f - record->pos_x) * 8.0e1f);
    if (record->looped) {
        result = result + 8;
    } else if (record->unk_1b && record->start >= 0.0f && record->state_s32 == 2) {
        result = (s32)((f32)result + clock_elapsed_scaled(record->start, 0.25f));
    }
    return result;
}

PPRet pp_thunk_snd_priority_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_calc((heap_800992AC_5440 *)nat_obj_at(NAT_SID_heap_800992AC_5440, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_snd_priority_calc = { "snd_priority_calc", 0x80098710u, "i", 'i', 32, pp_thunk_snd_priority_calc, 'g' };
