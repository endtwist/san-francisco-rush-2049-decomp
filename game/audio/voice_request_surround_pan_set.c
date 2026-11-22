/*
 * voice_request_surround_pan_set — queues an update of a voice's third parameter (the name
 * is not confirmed).
 *
 * `handle` selects a 24-byte entry (index handle & 255) of the voice table
 * whose address is at 0x80144C48; it is used only if the entry's handle (+8)
 * matches. If a pending request of kind 3 already exists for the entry (the
 * pending list is at 0x80146160) only its priority word (+24) is overwritten
 * with `value`. Otherwise a request node is taken from the free list 0x80146138,
 * set to kind 3 with the other three words (+16, +20, +28) at -2.0 ("unchanged")
 * and the value in +24, and queued by voice_request_post. Callers pass the
 * sound's third float parameter (default 0.0, clamped to -1..1 in
 * snd_start_cmd).
 *
 * ROM: 0x80095A24 (236 bytes)
 * Native: the voice entry and the request nodes are heap records (nat_voice.h); a handle whose index is not below the voice count names
 * no entry and is ignored; an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"

void pp_voice_request_surround_pan_set(s32 handle, f32 value);

/* The newest active request (the list is walked from its tail) of kind 3 that belongs to the voice `key` (ROM 0x800956BC, a copy of
 * voice_req_find held in this file), or NULL. */
static heap_800A4CB8_1536 *find_request(const heap_800A4CB8_384 *key)
{
    heap_800A4CB8_1536 *node;
    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}

/* Sets the third parameter (priority) of the request for the voice `handle` names: the pending kind-3 request when there is one, else a
 * new kind-3 request whose other three parameters are -2.0 (unchanged). */
void pp_voice_request_surround_pan_set(s32 handle, f32 value)
{
    heap_800A4CB8_384 *entry;
    heap_800A4CB8_1536 *node;

    if (handle == -1)
        return;
    entry = voice_slot((u32)(handle & 255));
    if (entry == NULL || entry->handle != handle)
        return;
    node = find_request(entry);
    if (node != NULL) {
        node->priority = value;
        return;
    }
    node = voice_req_free_back();
    if (node == NULL)
        return;
    node->busy = 0;
    voice_req_free_detach(node);
    node->kind = 3;
    node->value = -2.0f;
    node->key_s32 = entry;
    node->stream = -2.0f;
    node->route = -2.0f;
    node->priority = value;
    pp_voice_request_post(node);
}

PPRet pp_thunk_voice_request_surround_pan_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    voice_req_active_prepare();
    pp_voice_request_surround_pan_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_surround_pan_set = { "voice_request_surround_pan_set", 0x80095A24u, "if", 'v', 32, pp_thunk_voice_request_surround_pan_set, 'g' };
