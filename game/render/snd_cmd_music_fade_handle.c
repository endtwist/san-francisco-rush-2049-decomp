/*
 * snd_cmd_music_fade_handle — handles the music-fade command on the sound thread.
 *
 * Takes the tail node of the free request list at 0x80146138 (voice_req_free_list), clears its busy byte,
 * unlinks it (voice_req_free_detach), sets its kind to 4, clears its key and sets its value to `value` as a
 * float, then hands it to pp_voice_request_post (a direct call). Sent by sound-thread command 11.
 *
 * ROM: 0x800954A8 (128 bytes)
 * Native: the node is a heap_800A4CB8_1536 request record (voice_req_free_back makes it from the list's tail word); the list work is voice_req_free_detach and pp_voice_request_post on the node. An empty list is a fault (the original wrote through address 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"

void pp_snd_cmd_music_fade_handle(s32 value);
void pp_voice_request_post(heap_800A4CB8_1536 *req);

void pp_snd_cmd_music_fade_handle(s32 value)
{
    heap_800A4CB8_1536 *node = voice_req_free_back();

    if (node == NULL) {
        pp_fault("music fade without a free request node", 0);
    }
    node->busy = 0;
    voice_req_free_detach(node);
    node->kind = 4;
    node->key_s32 = NULL;
    node->value = (f32)value;
    pp_voice_request_post(node);
}

PPRet pp_thunk_snd_cmd_music_fade_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_snd_cmd_music_fade_handle((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_handle = { "snd_cmd_music_fade_handle", 0x800954A8u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_handle, 'g' };
