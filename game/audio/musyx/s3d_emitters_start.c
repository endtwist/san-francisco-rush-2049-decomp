/*
 * s3d_emitters_start — MusyX 3D sound: starts queued emitters group by
 * group.
 *
 * Each group (12-byte records from 0x8004FDA0) has a queue of waiting
 * emitters sorted loudest first and a pointer into its running list. A
 * waiting emitter starts at once if nothing is running in its group or its
 * volume beats the running one by more than the upper threshold; between the
 * two thresholds it must win 20 times in a row (counter at offset 62) first;
 * at or below the lower threshold it waits. Starting means synthFXStart()
 * with volume 127 and pan 64: on failure the emitter is marked finished
 * (unless flag 2), on success its fade-in starts from 0 (flag 0x100000), its
 * parameters are applied with s3d_fx_params_set() and the group's running
 * pointer moves on.
 *
 * ROM: 0x8001DC08 (472 bytes)
 *
 * dc-const: 8002D904=3E19999A,8002D908=3DA3D70A   (the two thresholds, rodata words compiled in)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_s3d.h"
#include "rom_calls.h"
void pp_s3d_fx_params_set(Emitter *em, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler);
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);

void pp_s3d_emitters_start(void);

/* s3d_emitters_start @ 0x8001DC08 (the thresholds are the rodata floats 0x8002D908 and 0x8002D904, compiled in) */
void pp_s3d_emitters_start(void)
{
    s32 i;
    arr_8004FF28_t *entry;
    Emitter *state;
    f32 difference;
    f32 upper;
    f32 lower;
    if (s3d.group_count > 0) {
        lower = 0.08f;
        upper = 0.15f;
        for (i = 0; i < s3d.group_count; i++) {
            arr_8004FDA0_t *group = &NAT_AT(arr_8004FDA0, i);
            for (entry = group->large; entry != NULL; entry = entry->next) {
                state = nat_emitter(entry->object);
                if (group->active != NULL) {
                    difference = entry->distance - group->active->distance;
                    if (difference <= lower)
                        continue;
                    if (difference <= upper) {
                        state->counter++;
                        if (state->counter < 20)
                            continue;
                    } else {
                        state->counter = 0;
                    }
                }
                state->handle = (u32)pp_synthFXStart(state->sound_id, 127, 64);
                if (state->handle == 4294967295u) {
                    if (!(state->flags & 2)) {
                        state->flags |= 262144;
                        state->flags &= ~131072u;
                    }
                } else {
                    state->fade = 0.0f;
                    state->flags |= 1048576;
                    pp_s3d_fx_params_set(state, entry->distance, entry->first, entry->second, entry->third, entry->fourth);
                    state->flags &= ~131072u;
                    if (group->active != NULL)
                        group->active = group->active->next;
                }
            }
        }
    }
}

PPRet pp_thunk_s3d_emitters_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitters_start();
    return r;
}
const PPPortInfo pp_info_s3d_emitters_start = { "s3d_emitters_start", 0x8001DC08u, "", 'v', 32, pp_thunk_s3d_emitters_start, 'g' };
