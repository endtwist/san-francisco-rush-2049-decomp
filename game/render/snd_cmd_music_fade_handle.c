/*
 * snd_cmd_music_fade_handle — handles the music-fade command on the sound thread.
 *
 * Takes the tail node of the free request list at 0x80146138 (voice_req_free_list), clears its busy byte,
 * unlinks it with list_remove, sets its kind to 4, clears its key and sets its value to `value` as a
 * float, then hands it to pp_voice_request_post (a direct call). Sent by sound-thread command 11.
 *
 * ROM: 0x800954A8 (128 bytes)
 * Native: the node is a heap_800A4CB8_1536 request record (the list's tail word is an N64 address in the model, so it becomes a pointer through nat_map_host); the list routines still take the list header and the node by N64 address. An empty list is a fault (the original wrote through address 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"

void pp_snd_cmd_music_fade_handle(s32 value);
void pp_voice_request_post(heap_800A4CB8_1536 *req);

void pp_snd_cmd_music_fade_handle(s32 value)
{
    heap_800A4CB8_1536 *node = (heap_800A4CB8_1536 *)nat_map_host(voice_req_free_list.tail);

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
    /* the request records are heap objects the state import has not made behind the list's tail word: make the tail node */
    if (voice_req_free_list.tail != 0)
        nat_obj_at(NAT_SID_heap_800A4CB8_1536, voice_req_free_list.tail);
    pp_snd_cmd_music_fade_handle((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_handle = { "snd_cmd_music_fade_handle", 0x800954A8u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_handle, 'g' };
