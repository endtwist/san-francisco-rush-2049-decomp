/*
 * voice_playing_check — tells whether a voice handle is playing.
 *
 * Under the sound lock (0x80142728), looks the handle up (snd_handle_lookup,
 * ROM 0x80091BA8). Returns 0 for a stale handle. By the node's state (+16):
 * 1 or 3 means playing; 2 means playing only if voice_is_active reports
 * the voice id linked at +60 as live; any other state is not playing.
 *
 * ROM: 0x800BF0A4 (164 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

s32 pp_voice_playing_check(s32 arg0);

s32 pp_voice_playing_check(s32 arg0)
{
    {
        s32 result;
        u32 e;
        rom_osRecvMesg(0x80142728u, 0, 1);
        e = snd_handle_lookup(arg0);
        if (e != 0)
            {
                if (pp_ld_s32(e + 16 /*.type*/) == 1 || pp_ld_s32(e + 16 /*.type*/) == 3)
                    {
                        result = 1;
                    }
                else
                    if (pp_ld_s32(e + 16 /*.type*/) != 2)
                        {
                            result = 0;
                        }
                    else
                        {
                            result = voice_is_active(pp_ld_s32(e + 60 /*.link*/));
                        }
            }
        else
            {
                result = 0;
            }
        rom_osSendMesg(0x80142728u, 0, 0);
        return result;
    }
}

PPRet pp_thunk_voice_playing_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_playing_check((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_playing_check = { "voice_playing_check", 0x800BF0A4u, "i", 'i', 32, pp_thunk_voice_playing_check, 'g' };
