/*
 * vid_list_find — MusyX synth: finds the id node for a public voice id in
 * the sorted used list (head 0x80050C50). Returns the node, or 0.
 *
 * ROM: 0x8001EAA0 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

VidNode *pp_vid_list_find(u32 key);

/* The used-id list is sorted by key. */
VidNode *pp_vid_list_find(u32 key)
{
    VidNode *node;
    node = vid_list.head;
    while (node != NULL) {
        if (key == node->key)
            return node;
        if (key < node->key)
            break;
        node = node->next;
    }
    return NULL;
}

PPRet pp_thunk_vid_list_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        VidNode *n = pp_vid_list_find(a[0].v.i);
        r.i = n ? nat_map_n64(n) : 0;
    }
    return r;
}
const PPPortInfo pp_info_vid_list_find = { "vid_list_find", 0x8001EAA0u, "i", 'i', 32, pp_thunk_vid_list_find, 'g' };
