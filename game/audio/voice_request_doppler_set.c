/*
 * voice_request_doppler_set — sets the route field of a voice's request node.
 *
 * The handle (-1 means none) selects a 24-byte entry of the voice table at
 * *0x80144C48 by its low byte; nothing happens unless that entry still holds
 * the handle. If the active request list already has a kind-3 node for the
 * entry, only its route (+28) is overwritten. Otherwise a node is taken from
 * the back of the free list (the node at +12), made a kind-3 request for the
 * entry with route set to the argument and the value (+16), stream (+20) and
 * priority (+24) fields set to -2.0f, and filed with voice_request_post.
 * voice_request_volume_set, voice_request_pan_set and voice_request_surround_pan_set do the same
 * for the value, stream and priority fields.
 *
 * voice_request_post (static copy) files a request node. A kind-2 node whose
 * entry has flag byte 1 clear first moves every active node for the same entry
 * to the free list 0x80146138, clears the entry's flag byte 0 and handle, and
 * puts itself on the front of the free list. Any other node, and any kind-4
 * node, is put on the front of the active list 0x80146160.
 *
 * voice_req_find returns an active node of kind 3 for the entry, or 0.
 *
 * ROM: 0x8009570C (236 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * ROM: 0x800956BC (80 bytes)  voice_req_find
 * Native: the voice table is an array of 24-byte voice records (the record at slot i is made at the table address + 24 * i, as nat_snd.h
 * does for the sound nodes); the request nodes are heap records linked through typed pointers. The free list tail word of the model holds
 * the address of a request node (a heap object). An exhausted request pool drops the request: the original then stored through address 0
 * (a store no native member holds) and the list calls ignored the null node, so no word of the model differs.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

typedef heap_800A4CB8_1536 VoiceReq;
typedef heap_800A4CB8_384 VoiceSlot;

#define VOICE_SLOT_N64_SIZE 24u
#define VOICE_SLOTS 256u            /* the handle's low byte selects the slot */

static void pp_voice_request_post(VoiceReq *req);
static VoiceReq *pp_voice_req_find(const VoiceSlot *key);
void pp_voice_request_doppler_set(s32 handle, f32 value);

/* The voice record at slot `index` (0..255) of the voice table. */
static VoiceSlot *voice_slot(u32 index)
{
    return (VoiceSlot *)nat_obj_at(NAT_SID_heap_800A4CB8_384, nat_map_n64(snd_voices.table) + index * VOICE_SLOT_N64_SIZE);
}

/* Files a request: a kind-2 request for a voice that is not held cancels the queued requests for the same voice (they go back to the
 * request free list), clears the voice and goes to the free list itself; every other request is queued as active. */
static void pp_voice_request_post(VoiceReq *req)
{
    const u32 active = 0x80146160u, freel = 0x80146138u;
    if (req->kind == 2) {
        VoiceSlot *voice = req->key_s32;
        if (voice->hold == 0) {
            VoiceReq *node = voice_req_active_list.tail;
            while (node != NULL) {
                VoiceReq *previous = node->prev_link;
                if (voice == node->key_s32) {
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

/* The newest active request (the list is walked from its tail) of kind 3 for the voice `key`, or NULL. */
static VoiceReq *pp_voice_req_find(const VoiceSlot *key)
{
    VoiceReq *node;

    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}

/* Sets the doppler (route) field of the kind-3 request of the voice that `handle` names, queueing a new request when it has none. */
void pp_voice_request_doppler_set(s32 handle, f32 value)
{
    VoiceSlot *voice;
    VoiceReq *req;

    if (handle == -1 || snd_voices.table == NULL)
        return;
    voice = voice_slot((u32)handle & (VOICE_SLOTS - 1u));
    if (handle != voice->handle)
        return;
    req = pp_voice_req_find(voice);
    if (req != NULL) {
        req->route = value;
        return;
    }
    if (voice_req_free_list.tail == 0)
        return;
    req = (VoiceReq *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, voice_req_free_list.tail);
    req->busy = 0;
    list_remove(0x80146138u, nat_map_n64(req));
    req->kind = 3;
    req->value = -2.0f;
    req->key_s32 = voice;
    req->stream = -2.0f;
    req->priority = -2.0f;
    req->route = value;
    pp_voice_request_post(req);
}

PPRet pp_thunk_voice_request_doppler_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the request records are heap objects the state import has not made behind the active list's tail: make the tail and the chain behind it */
    if (voice_req_active_list.tail != NULL && nat_obj_n64(voice_req_active_list.tail) == 0)
        voice_req_active_list.tail = (VoiceReq *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req_active_list.tail));
    pp_voice_request_doppler_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_doppler_set = { "voice_request_doppler_set", 0x8009570Cu, "if", 'v', 32, pp_thunk_voice_request_doppler_set, 'g' };
