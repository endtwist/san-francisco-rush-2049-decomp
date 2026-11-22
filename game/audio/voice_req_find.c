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

heap_800A4CB8_1536 *pp_voice_req_find(const heap_800A4CB8_384 *key);

/* The newest active request (the list is walked from its tail) of kind 3 that belongs to the voice entry `key`, or NULL. */
heap_800A4CB8_1536 *pp_voice_req_find(const heap_800A4CB8_384 *key)
{
    heap_800A4CB8_1536 *node;

    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}
