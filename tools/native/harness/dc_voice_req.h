/*
 * dc_voice_req.h -- the ends of the voice request lists for the harness (dc-pre of the request units: tools/native/dc_headers.tsv).
 *
 * The head and tail of a request list are pointer members of a global block, which the state import leaves without a record (a token): the nodes are
 * made, and with them the chain of records they link through. (Was voice.h's; the game never needs it.)
 */
#ifndef DC_VOICE_REQ_H
#define DC_VOICE_REQ_H
#include "native/voice.h"
#include "../tools/native/harness/n64_ser.h"

static inline void voice_req_node_prepare(VoiceReq **slot)
{
    if (*slot != NULL && *slot != PTR_NONE && n64_obj_n64(*slot) == 0)
        *slot = (VoiceReq *)n64_obj_at(SID_VoiceReq, n64_map(*slot));
}

/* both ends of the active list and of the free list */
static inline void voice_req_lists_prepare(void)
{
    voice_req_node_prepare(&voice_req_active_list.head);
    voice_req_node_prepare(&voice_req_active_list.tail);
    voice_req_node_prepare(&voice_req_free_list.head);
    voice_req_node_prepare(&voice_req_free_list.tail);
}
#endif
