/*
 * snd_voice_rank_apply — starts or stops a sound's voice by its rank (the name
 * does not match).
 *
 * Callback of the in-order walk of the priority tree in sound_frame_update;
 * `v` is a tree entry (sound node at +8) and `dist` its rank in the walk. A
 * sound in state 1 is left alone. A sound in state 2 (playing) is stopped, with
 * a stop command (opcode 5), when its rank is at least 0.75 times the voice
 * limit (snd_manager_80146200.voice_limit), or when it is a looping sound whose level (+36) is 0.0 or
 * less and more than 0.2 of the sound clock has passed since its start; a sound
 * over the limit that is not playing is left waiting. Otherwise a sound that is
 * not yet playing gets a voice start command (opcode 3) if its level is above
 * 0.1 or it is not looped and its mode (+20) is 1. Each command comes from
 * snd_cmd_alloc, is stored in the queue snd_stop_queue (stops, counter snd_cmds.stop_count)
 * or snd_start_queue (starts, counter snd_cmds.start_count) for sound_frame_update to send,
 * and increments the sound's pending-command count (+26).
 *
 * ROM: 0x800951E0 (444 bytes)
 * Native: the two queues are arrays of command block pointers (SndCmdQueue); the command names its sound in its payload word (nat_sndcmd.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_sndcmd.h"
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
        c = pp_snd_cmd_alloc();
        NAT_AT(snd_stop_queue.slots, snd_cmds.stop_count++) = c;
        c->kind = 5;
        snd_cmd_set_node(c, s);
        s->msg_count++;
        return;
    }
    if (s->state_s32 == 2)
        return;
    if (s->pos_x > 0.1f || (!s->looped && s->mode == 1)) {
        c = pp_snd_cmd_alloc();
        NAT_AT(snd_start_queue.slots, snd_cmds.start_count++) = c;
        c->kind = 3;
        snd_cmd_set_node(c, s);
        s->msg_count++;
    }
}
