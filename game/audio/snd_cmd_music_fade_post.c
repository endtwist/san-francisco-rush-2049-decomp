/*
 * snd_cmd_music_fade_post — posts sound command 11 with a one-byte argument.
 *
 * Takes the command lock 0x80142728 (blocking), allocates a command block,
 * sets opcode 11 (+2) and stores (s8)arg0 at +4, gives the lock back and sends
 * the block to the sound thread's queue 0x801427A8. The sound thread's opcode 11
 * hands the byte to 0x800954A8. The callers are the audio option handlers.
 *
 * ROM: 0x800D6E00 (116 bytes)
 */
#include "pp_rt.h"

void pp_snd_cmd_music_fade_post(s32 arg0);

void pp_snd_cmd_music_fade_post(s32 arg0)
{
    {
        u32 sp1C;
        u32 temp_v0;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 11);
        pp_st_s8(temp_v0 + 4 * 1u, (s8)arg0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(sp1C), pp_ai(0));
    }
}

PPRet pp_thunk_snd_cmd_music_fade_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_post((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_post = { "snd_cmd_music_fade_post", 0x800D6E00u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_post, 'g' };
