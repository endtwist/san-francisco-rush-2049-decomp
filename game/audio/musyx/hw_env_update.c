/*
 * hw_env_update — MusyX hardware layer: steps a voice's ADSR envelope by one
 * subframe.
 *
 * The envelope position is a 16.16 step counter advanced by samples * 32000
 * / output rate (scaled to match). If the voice's key-held flag (offset 1)
 * is clear and it is not already releasing, it jumps to the release phase.
 * When the step counter passes the phase's step count the phase moves on:
 * attack (0) goes to decay (1, from 1.0 down to the sustain level), decay
 * goes to sustain (2, which holds the sustain level and returns), and
 * release (3) ends the voice: `active` is cleared and the level set to 0.
 * Otherwise the level is a linear interpolation between the phase's start
 * and target values.
 *
 * ROM: 0x80011A64 (440 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_env_update(AudioState *audio, u16 samples, u8 *active);

void pp_hw_env_update(AudioState *audio, u16 samples, u8 *active)
{
    u32 increment;
    f32 ratio;
    increment = pp_div_u32(samples * 32000u, hw.ai_sample_rate) << 11;
    if (audio->held == 0 && audio->env_state != 3) {
        audio->env_state = 3;
        audio->step = 0;
        audio->saved_value = audio->value;
        audio->scale = 0.0f;
        audio->count = audio->release_count;
    } else if ((audio->step >> 16) >= audio->count) {
        switch ((s32)audio->env_state) {
        case 0:
            audio->env_state = 1;
            audio->step = 0;
            audio->saved_value = 1.0f;
            audio->scale = audio->sustain;
            audio->count = audio->decay_count;
            break;
        case 1:
            audio->env_state = 2;
            audio->saved_value = audio->sustain;
            audio->scale = audio->sustain;
            audio->value = audio->sustain;
            return;
        case 3:
            *active = 0;
            audio->value = 0.0f;
            return;
        }
    }
    if (audio->count != 0) {
        ratio = (f32)audio->step / ((f32)(s32)audio->count * 65536.0f);
    } else {
        ratio = 1.0f;
    }
    audio->value = (audio->scale - audio->saved_value) * ratio + audio->saved_value;
    audio->step = audio->step + increment;
}

PPRet pp_thunk_hw_env_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the flag byte is a byte of a word of the caller's emulated frame (big-endian: byte k of a cell is host byte 3 - k) */
    u8 *active = (u8 *)nat_cell(a[2].v.i & ~3u) + (3 - (a[2].v.i & 3));
    pp_hw_env_update((AudioState *)nat_ptr(a[0].v.i), (u16)a[1].v.i, active);
    return r;
}
const PPPortInfo pp_info_hw_env_update = { "hw_env_update", 0x80011A64u, "iii", 'v', 32, pp_thunk_hw_env_update, 'g' };
