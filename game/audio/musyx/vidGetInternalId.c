/*
 * vidGetInternalId — MusyX synth: maps a public voice id to the internal
 * voice id (the voice index is the low byte), or -1 if the id is unknown.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EAA0 (76 bytes)  vid_list_find
 * ROM: 0x8001EDF4 (64 bytes)  vidGetInternalId
 */
#include "pp_rt.h"
#include "state.h"

static u32 pp_vid_list_find(u32 key);
s32 pp_vidGetInternalId(u32 key);

static u32 pp_vid_list_find(u32 key)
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

s32 pp_vidGetInternalId(u32 key)
{
    {
        u32 node;
        if (key != 4294967295u)
            {
                node = pp_vid_list_find(key);
                if (node != 0)
                    return pp_ld_s32(node + 12 /*SequenceNode.value*/);
            }
        return -1;
    }
}

PPRet pp_thunk_vidGetInternalId(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_vidGetInternalId(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vidGetInternalId = { "vidGetInternalId", 0x8001EDF4u, "i", 'i', 32, pp_thunk_vidGetInternalId, 'g' };
