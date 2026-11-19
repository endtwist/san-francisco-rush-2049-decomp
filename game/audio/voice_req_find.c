/*
 * voice_req_find — finds a voice request by key.
 *
 * Walks the voice-request list at 0x80146160 starting at the word at +12
 * of the list header and following the link at +4 of each node. Returns
 * the first node whose kind byte (+8) is 3 and whose key (+12) equals the
 * argument, or 0 when none matches.
 *
 * ROM: 0x800956BC (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

heap_800A4CB8_1536 *voice_req_find(const heap_800A4CB8_384 *key);

/* The newest active request (the list is walked from its tail) of kind 3 that belongs to the voice entry `key`, or NULL. */
heap_800A4CB8_1536 *voice_req_find(const heap_800A4CB8_384 *key)
{
    heap_800A4CB8_1536 *node;

    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}

PPRet pp_thunk_voice_req_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    heap_800A4CB8_1536 *node;

    /* the request records are heap objects the state import has not made behind the list's tail (a pointer member of a global block does not
     * get one): make the tail and, with it, the chain of records it links back through */
    if (voice_req_active_list.tail != NULL && nat_obj_n64(voice_req_active_list.tail) == 0)
        voice_req_active_list.tail = (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req_active_list.tail));
    node = voice_req_find((const heap_800A4CB8_384 *)nat_map_host(a[0].v.i));

    r.i = node != NULL ? nat_map_n64(node) : 0;
    return r;
}
const PPPortInfo pp_info_voice_req_find = { "voice_req_find", 0x800956BCu, "i", 'i', 32, pp_thunk_voice_req_find, 'g' };
