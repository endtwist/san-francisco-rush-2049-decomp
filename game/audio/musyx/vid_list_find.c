/*
 * vid_list_find — MusyX synth: finds the id node for a public voice id in
 * the sorted used list (head 0x80050C50). Returns the node, or 0.
 *
 * ROM: 0x8001EAA0 (76 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_vid_list_find(u32 key);

u32 pp_vid_list_find(u32 key)
{
    {
        u32 node;
        node = LD(vid_list.head);
        while (node != 0)
            {
                if (key == pp_ld_u32(node + 8 /*SequenceNode.key*/))
                    return node;
                if (key < pp_ld_u32(node + 8 /*SequenceNode.key*/))
                    break;
                node = pp_ld_u32(node + 0 /*SequenceNode.next*/);
            }
        return 0;
    }
}

PPRet pp_thunk_vid_list_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_vid_list_find(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vid_list_find = { "vid_list_find", 0x8001EAA0u, "i", 'i', 32, pp_thunk_vid_list_find, 'g' };
