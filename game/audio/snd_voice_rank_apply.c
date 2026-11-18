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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static s32 pp_clock_deadline_passed(f32 x, f32 delta);
void pp_snd_voice_rank_apply(u32 v, s32 dist);

/* True once the sound clock (wraps at 14400.0) has passed x + delta (ROM 0x80095198). */
static
s32 pp_clock_deadline_passed(f32 x, f32 delta)
{
    {
        f32 sum = x + delta;
        if (LD(st_clock) < x)
            sum = sum - 1.44e4f;
        return sum < LD(st_clock);
    }
}

void pp_snd_voice_rank_apply(u32 v, s32 dist)
{
    {
        u32 s;
        u32 c;
        s = LDR(heap_800992AC_960, v, sound);
        if (pp_ld_s32(s + 16 /*Sound.state*/) == 2)
            {
            }
        else
            if (pp_ld_s32(s + 16 /*Sound.state*/) == 1)
                {
                    return;
                }
        if ((f32)dist >= (f32)LD(snd_manager.voice_limit) * 0.75f || (LDR(heap_800992AC_5440, s, looped) && pp_ld_s32(s + 16 /*Sound.state*/) == 2 && LDR(heap_800992AC_5440, s, pos_x) <= 0.0f && pp_clock_deadline_passed(LDR(heap_800992AC_5440, s, start), 0.2f)))
            {
                if (pp_ld_s32(s + 16 /*Sound.state*/) != 2)
                    {
                        return;
                    }
                c = snd_cmd_alloc();
                pp_st_u32(0x80143CF0u + (u32)({ u32 _t1 = 0x80110250u; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 4u, c);
                pp_st_s8(c + 2 /*Cmd.kind*/, 5);
                pp_st_u32(c + 4 /*Cmd.sound*/, LDR(heap_800992AC_960, v, sound));
                ({ u32 _t2 = pp_ld_u32(c + 4 /*Cmd.sound*/) + 26 /*Sound.refs*/; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _o; });
                return;
            }
        if (pp_ld_s32(s + 16 /*Sound.state*/) == 2)
            {
                return;
            }
        if (LDR(heap_800992AC_5440, s, pos_x) > 0.1f || (!LDR(heap_800992AC_5440, s, looped) && LDR(heap_800992AC_5440, s, mode) == 1))
            {
                c = snd_cmd_alloc();
                pp_st_u32(0x80143AE8u + (u32)({ u32 _t3 = 0x8011024Cu; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 4u, c);
                pp_st_s8(c + 2 /*Cmd.kind*/, 3);
                pp_st_u32(c + 4 /*Cmd.sound*/, LDR(heap_800992AC_960, v, sound));
                ({ u32 _t4 = pp_ld_u32(c + 4 /*Cmd.sound*/) + 26 /*Sound.refs*/; u8 _o = pp_ld_u8(_t4); u8 _n = (u8)(_o + 1); pp_st_u8(_t4, _n); _o; });
            }
    }
}

PPRet pp_thunk_snd_voice_rank_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_voice_rank_apply(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_voice_rank_apply = { "snd_voice_rank_apply", 0x800951E0u, "ii", 'v', 32, pp_thunk_snd_voice_rank_apply, 'g' };
