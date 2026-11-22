/*
 * snd_voice_rank_apply — starts or stops a sound's voice by its rank (the name
 * does not match).
 *
 * Callback of the in-order walk of the priority tree in sound_frame_update;
 * `v` is a tree entry (sound node at +8) and `dist` its rank in the walk. A
 * sound in state 1 is left alone. A sound in state 2 (playing) is stopped, with
 * a stop command (opcode 5), when its rank is at least 0.75 times the voice
 * limit (0x80146200), or when it is a looping sound whose level (+36) is 0.0 or
 * less and more than 0.2 of the sound clock has passed since its start; a sound
 * over the limit that is not playing is left waiting. Otherwise a sound that is
 * not yet playing gets a voice start command (opcode 3) if its level is above
 * 0.1 or it is not looped and its mode (+20) is 1. Each command comes from
 * snd_cmd_alloc, is stored in the array 0x80143CF0 (stops, counter 0x80110250)
 * or 0x80143AE8 (starts, counter 0x8011024C) for sound_frame_update to send,
 * and increments the sound's pending-command count (+26).
 *
 * ROM: 0x800951E0 (444 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

static s32 pp_clock_deadline_passed(f32 x, f32 delta);
void pp_snd_voice_rank_apply(heap_800992AC_960 *v, s32 dist);

static s32 pp_clock_deadline_passed(f32 x, f32 delta)
{
    f32 sum = x + delta;
    if (clock < x)
        sum = sum - 1.44e4f;
    return sum < clock;
}

/* Queues the stop (state 2, far or silent looped sound) or the start (state 0, audible) of the sound of voice slot v. */
void pp_snd_voice_rank_apply(heap_800992AC_960 *v, s32 dist)
{
    heap_800992AC_5440 *s = v->sound;
    SndCmdSlot *c;
    if (s->state_s32 == 1)
        return;
    if ((f32)dist >= (f32)snd_manager_80146200.voice_limit * 0.75f ||
        (s->looped && s->state_s32 == 2 && s->pos_x <= 0.0f && pp_clock_deadline_passed(s->start, 0.2f))) {
        if (s->state_s32 != 2)
            return;
        c = (SndCmdSlot *)nat_map_host((u32)pp_snd_cmd_alloc());
        NAT_AT(arr_80143CF0, snd_cmds.stop_count++) = nat_map_n64(c);
        c->kind = 5;
        c->value = nat_map_n64(v->sound);
        v->sound->msg_count++;
        return;
    }
    if (s->state_s32 == 2)
        return;
    if (s->pos_x > 0.1f || (!s->looped && s->mode == 1)) {
        c = (SndCmdSlot *)nat_map_host((u32)pp_snd_cmd_alloc());
        NAT_AT(arr_80143AE8, snd_cmds.start_count++) = nat_map_n64(c);
        c->kind = 3;
        c->value = nat_map_n64(v->sound);
        v->sound->msg_count++;
    }
}

PPRet pp_thunk_snd_voice_rank_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_voice_rank_apply((heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_voice_rank_apply = { "snd_voice_rank_apply", 0x800951E0u, "ii", 'v', 32, pp_thunk_snd_voice_rank_apply, 'g' };
