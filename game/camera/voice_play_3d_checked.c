/*
 * voice_play_3d_checked — starts a positioned voice unless sound is off.
 *
 * Returns -1 when the sound-enabled byte 0x8010FFC0 is 0 or when the sound index
 * is -1; otherwise passes its nine arguments (position pointers, three floats,
 * a scalar, index and flags) on to voice_play_3d and returns that result.
 *
 * ROM: 0x800AEFE0 (132 bytes)
 */
#include "native/types.h"

s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
s32 voice_play_3d_checked(const f32 *pos, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final);

/* voice_play_3d_checked @ 0x800AEFE0: `pos` is the 3-float position the voice is played at (voice_play_3d stores it in the voice entity). */
s32 voice_play_3d_checked(const f32 *pos, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final)
{
    if (!sfx_enable.enabled)
        return -1;
    if (index == -1)
        return -1;
    return pp_voice_play_3d(pos, second, x, y, z, scalar, index, mode, flags, final);
}
