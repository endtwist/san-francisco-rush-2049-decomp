/*
 * snd_master_volume_set — sets the music and/or effects master volume.
 *
 * Takes a volume in 0..1, a channel and two flags. With the first flag set it
 * calls sndMasterVolume with value * 127 * the float at 0x80123A6C (music
 * group); with the second it calls it with value * 127 (effects group). Both
 * are cast to a byte.
 *
 * ROM: 0x80095528 (404 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);

void pp_snd_master_volume_set(f32 value, u16 channel, s32 first, s32 second);

void pp_snd_master_volume_set(f32 value, u16 channel, s32 first, s32 second)
{
    if (first)
        pp_sndMasterVolume((u8)pp_f2i_u32((value * 127.0f) * unk_80123A6C), channel, 1, 0);
    if (second)
        pp_sndMasterVolume((u8)pp_f2i_u32(value * 127.0f), channel, 0, 1);
}

PPRet pp_thunk_snd_master_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_master_volume_set(a[0].v.f, (u16)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_master_volume_set = { "snd_master_volume_set", 0x80095528u, "fiii", 'v', 32, pp_thunk_snd_master_volume_set, 'g' };
