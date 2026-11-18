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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_snd_cmd_music_fade_handle(s32 value);

void pp_snd_cmd_music_fade_handle(s32 value)
{
    {
        u32 node = LD(voice_req_free_list.tail);
        STR(heap_800A4CB8_1536, node, busy, 0);
        list_remove(0x80146138u, node);
        STR(heap_800A4CB8_1536, node, kind, 4);
        pp_st_u32(node + 12 /*Node.entry*/, 0);
        pp_st_f32(node + 16 /*Node.value*/, (f32)value);
        voice_request_post(node);
    }
}

PPRet pp_thunk_snd_cmd_music_fade_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_handle((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_handle = { "snd_cmd_music_fade_handle", 0x800954A8u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_handle, 'g' };
