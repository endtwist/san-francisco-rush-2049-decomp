/*
 * snd_cmd_music_fade_handle — handles the music-fade command on the sound thread.
 *
 * Takes the head node of the command list at 0x80146138, clears its busy byte,
 * unlinks it with list_remove, sets its kind to 4 and its value to `value` as a
 * float, then hands it to voice_request_post. Sent by sound-thread command 11.
 *
 * ROM: 0x800954A8 (128 bytes)
 */
#include "pp_rt.h"

void pp_snd_cmd_music_fade_handle(s32 value);

void pp_snd_cmd_music_fade_handle(s32 value)
{
    {
        u32 node = pp_ld_u32(0x80146138u + 12 /*List.head*/);
        pp_st_u8(node + 9 /*Node.busy*/, 0);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146138u), pp_ai(node));
        pp_st_u8(node + 8 /*Node.kind*/, 4);
        pp_st_u32(node + 12 /*Node.entry*/, 0);
        pp_st_f32(node + 16 /*Node.value*/, (f32)value);
        pp_call_v(0x800953CCu, "i", "voice_request_post", 1, pp_ai(node));
    }
}

PPRet pp_thunk_snd_cmd_music_fade_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_handle((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_handle = { "snd_cmd_music_fade_handle", 0x800954A8u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_handle, 'g' };
