/*
 * sound_position_update — starts or stops a sound's voice by its rank (the name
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

static s32 pp_clock_deadline_passed(f32 x, f32 delta);
void pp_sound_position_update(u32 v, s32 dist);

/* True once the sound clock (wraps at 14400.0) has passed x + delta (ROM 0x80095198). */
static
s32 pp_clock_deadline_passed(f32 x, f32 delta)
{
    {
        f32 sum = x + delta;
        if (pp_ld_f32(0x80152748u) < x)
            sum = sum - 1.44e4f;
        return sum < pp_ld_f32(0x80152748u);
    }
}

void pp_sound_position_update(u32 v, s32 dist)
{
    {
        u32 s;
        u32 c;
        s = pp_ld_u32(v + 8 /*Voice.sound*/);
        if (pp_ld_s32(s + 16 /*Sound.state*/) == 2)
            {
            }
        else
            if (pp_ld_s32(s + 16 /*Sound.state*/) == 1)
                {
                    return;
                }
        if ((f32)dist >= (f32)pp_ld_s32(0x80146200u) * 0.75f || (pp_ld_s8(s + 25 /*Sound.looped*/) && pp_ld_s32(s + 16 /*Sound.state*/) == 2 && pp_ld_f32(s + 36 /*Sound.level*/) <= 0.0f && pp_clock_deadline_passed(pp_ld_f32(s + 32 /*Sound.start*/), 0.2f)))
            {
                if (pp_ld_s32(s + 16 /*Sound.state*/) != 2)
                    {
                        return;
                    }
                c = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                pp_st_u32(0x80143CF0u + (u32)({ u32 _t1 = 0x80110250u; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 4u, c);
                pp_st_s8(c + 2 /*Cmd.kind*/, 5);
                pp_st_u32(c + 4 /*Cmd.sound*/, pp_ld_u32(v + 8 /*Voice.sound*/));
                ({ u32 _t2 = pp_ld_u32(c + 4 /*Cmd.sound*/) + 26 /*Sound.refs*/; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _o; });
                return;
            }
        if (pp_ld_s32(s + 16 /*Sound.state*/) == 2)
            {
                return;
            }
        if (pp_ld_f32(s + 36 /*Sound.level*/) > 0.1f || (!pp_ld_s8(s + 25 /*Sound.looped*/) && pp_ld_s32(s + 20 /*Sound.mode*/) == 1))
            {
                c = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                pp_st_u32(0x80143AE8u + (u32)({ u32 _t3 = 0x8011024Cu; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 4u, c);
                pp_st_s8(c + 2 /*Cmd.kind*/, 3);
                pp_st_u32(c + 4 /*Cmd.sound*/, pp_ld_u32(v + 8 /*Voice.sound*/));
                ({ u32 _t4 = pp_ld_u32(c + 4 /*Cmd.sound*/) + 26 /*Sound.refs*/; u8 _o = pp_ld_u8(_t4); u8 _n = (u8)(_o + 1); pp_st_u8(_t4, _n); _o; });
            }
    }
}

PPRet pp_thunk_sound_position_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_position_update(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_position_update = { "sound_position_update", 0x800951E0u, "ii", 'v', 32, pp_thunk_sound_position_update, 'g' };
