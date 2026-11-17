/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : results_time_display
 *   ROM addr : 0x800BF0A4   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/results_time_display.c (byte-matched; lock src/blob/results_time_display.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_playing_check.c (see docs/058). */
#include "pp_rt.h"

s32 pp_voice_playing_check(s32 arg0);

/* results_time_display @ 0x800BF0A4: mechanically ported by port.py */
s32 pp_voice_playing_check(s32 arg0)
{
    {
        s32 result;
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_call_i(0x80091BA8u, "i", "snd_handle_lookup", 1, pp_ai((u32)arg0));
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
                            result = (s32)pp_call_i(0x800987E8u, "i", "voice_is_active", 1, pp_ai((u32)pp_ld_s32(e + 60 /*.link*/)));
                        }
            }
        else
            {
                result = 0;
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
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
