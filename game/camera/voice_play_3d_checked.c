/*
 * voice_play_3d_checked — starts a positioned voice unless sound is off.
 *
 * Returns -1 when the sound-enabled byte 0x8010FFC0 is 0 or when the sound index
 * is -1; otherwise passes its nine arguments (position pointers, three floats,
 * a scalar, index and flags) on to voice_play_3d and returns that result.
 *
 * ROM: 0x800AEFE0 (132 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef voice_play_3d_checked   /* rom_calls.h: the registry call of this function */

s32 voice_play_3d_checked(const f32 *pos, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final);

/* voice_play_3d_checked @ 0x800AEFE0: `pos` is the 3-float position the voice is played at (voice_play_3d stores it in the voice entity). The callee is
 * not converted yet: it takes the position's address. */
s32 voice_play_3d_checked(const f32 *pos, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final)
{
    if (!sfx_enable.unk_0)
        return -1;
    if (index == -1)
        return -1;
    return voice_play_3d(pos != NULL ? nat_map_n64(pos) : 0, second, x, y, z, scalar, index, mode, flags, final);
}

PPRet pp_thunk_voice_play_3d_checked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)voice_play_3d_checked(a[0].v.i != 0 ? (const f32 *)nat_ptr(a[0].v.i) : NULL, (s32)a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, (s32)a[6].v.i, (s32)a[7].v.i, (s32)a[8].v.i, (u8)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_voice_play_3d_checked = { "voice_play_3d_checked", 0x800AEFE0u, "iiffffiiii", 'i', 32, pp_thunk_voice_play_3d_checked, 'g' };
