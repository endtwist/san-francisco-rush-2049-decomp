/*
 * voice_request_start — starts a voice request and returns its handle.
 *
 * Arguments: a resource id (-1 returns -1), a value and a stream float. It
 * takes the first unused entry (flag byte 0 clear) among the 0x801460F4 24-byte
 * entries of the voice table at *0x80144C48, marks it in use with state -1, and
 * gives it the handle (counter << 8) | index, where the counter (0x80110288)
 * counts from 1 and wraps at 0xFFFFFF. With no free entry it returns -1.
 * Otherwise it takes a node from the back of the free list (the node at +12)
 * 0x80146138, makes it a kind-0 request for the entry with value and stream set
 * from the arguments, files it with voice_request_post and returns the handle.
 * Nothing here saves state.
 *
 * voice_request_post (static copy) files a request node. A kind-2 node whose
 * entry has flag byte 1 clear first moves every active node for the same entry
 * to the free list 0x80146138, clears the entry's flag byte 0 and handle, and
 * puts itself on the front of the free list. Any other node, and any kind-4
 * node, is put on the front of the active list 0x80146160.
 *
 * ROM: 0x80095D04 (436 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * Native: the voice entries and the request nodes are heap records (nat_voice.h). The handle carries the slot index in its low byte, so a
 * table of more than 256 voices is not addressable (voice_slot refuses an index above 255). With the node pool used up the call returns -1 before
 * it takes an entry (the original stores through address 0 + offset there).
 *
 * dc-vary: 80110288=00FFFFFF; 80110288=00FFFFFE; 80110288=01000000   (the handle counter at its wrap point)
 * dc-keep: 801460F4-801460F7   (the voice count, 16 in every session: a perturbed count would read past the table)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"

s32 pp_voice_request_start(s32 resource, f32 value, f32 stream);

/* Queues a voice request (ROM 0x800953CC, a copy of voice_request_post held in this file): a request of kind 2 for a voice that is not held
 * cancels the requests queued for the same voice (they go back to the free list), clears the voice and goes to the free list itself; every
 * other request is queued as active. The lists are the game's generic lists (list_remove / list_insert_before take the list and the record
 * by address). */
static void post_request(heap_800A4CB8_1536 *req)
{
    const u32 active = 0x80146160u, freel = 0x80146138u;
    if (req->kind == 2) {
        heap_800A4CB8_384 *voice = req->key_s32;
        if (voice->hold == 0) {
            heap_800A4CB8_1536 *node = voice_req_active_list.tail;
            while (node != NULL) {
                heap_800A4CB8_384 *node_voice = node->key_s32;
                heap_800A4CB8_1536 *previous = node->prev_link;
                if (voice == node_voice) {
                    list_remove(active, nat_map_n64(node));
                    list_insert_before(freel, nat_map_n64(node), voice_req_free_list.head);
                    voice = req->key_s32;
                }
                node = previous;
            }
            voice->in_use = 0;
            voice->handle = 0;
            list_insert_before(freel, nat_map_n64(req), voice_req_free_list.head);
            return;
        }
    }
    list_insert_before(active, nat_map_n64(req), nat_map_n64(voice_req_active_list.head));
}

/* Starts a request for the resource: takes the first unused voice entry, gives it a new handle and posts a kind-0 request carrying value
 * and stream. Returns the handle, or -1 for resource -1, no unused entry or no free request node. */
s32 pp_voice_request_start(s32 resource, f32 value, f32 stream)
{
    heap_800A4CB8_384 *entry = NULL;
    heap_800A4CB8_1536 *submission;
    u32 i;

    if (resource == -1)
        return -1;
    submission = voice_req_free_back();
    if (submission == NULL)
        return -1;
    for (i = 0;; i++) {
        heap_800A4CB8_384 *slot = voice_slot(i);
        if (slot == NULL)
            break;
        if (slot->in_use == 0) {
            slot->fx_handle = (u32)-1;
            slot->in_use = 1;
            slot->hold = 0;
            slot->stopping = 0;
            slot->key_off_sent = 0;
            slot->stop_marked = 0;
            slot->deferred = 0;
            slot->handle = (s32)((snd_voices_80110288.handle_counter << 8) | i);
            if (snd_voices_80110288.handle_counter >= 16777215)
                snd_voices_80110288.handle_counter = 1;
            else
                snd_voices_80110288.handle_counter = snd_voices_80110288.handle_counter + 1;
            entry = slot;
            break;
        }
    }
    if (entry == NULL)
        return -1;
    submission->busy = 0;
    list_remove(0x80146138u, nat_map_n64(submission));
    submission->kind = 0;
    submission->key_s32 = entry;
    entry->resource = resource;
    submission->value = value;
    submission->stream = stream;
    post_request(submission);
    return entry->handle;
}

PPRet pp_thunk_voice_request_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    voice_req_active_prepare();
    r.i = (u32)pp_voice_request_start((s32)a[0].v.i, a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_start = { "voice_request_start", 0x80095D04u, "iff", 'i', 32, pp_thunk_voice_request_start, 'g' };
