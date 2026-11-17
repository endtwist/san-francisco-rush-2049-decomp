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
#include "rom_calls.h"

void pp_snd_cmd_music_fade_post(s32 arg0);

void pp_snd_cmd_music_fade_post(s32 arg0)
{
    {
        u32 sp1C;
        u32 temp_v0;
        rom_osRecvMesg(0x80142728u, 0, 1);
        temp_v0 = snd_cmd_alloc();
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 11);
        pp_st_s8(temp_v0 + 4 * 1u, (s8)arg0);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, sp1C, 0);
    }
}

PPRet pp_thunk_snd_cmd_music_fade_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_post((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_post = { "snd_cmd_music_fade_post", 0x800D6E00u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_post, 'g' };
