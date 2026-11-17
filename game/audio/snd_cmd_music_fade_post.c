/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : snd_cmd_music_fade_post
 *   ROM addr : 0x800D6E00   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D6E00.c (byte-matched; lock src/blob/func_800D6E00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/snd_cmd_music_fade_post.c (see docs/058). */
#include "pp_rt.h"

void pp_snd_cmd_music_fade_post(s32 arg0);

/* snd_cmd_music_fade_post @ 0x800D6E00: mechanically ported by port.py */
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
