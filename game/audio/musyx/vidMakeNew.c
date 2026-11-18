/*
 * vidMakeNew — MusyX synth: gives a voice a new public id.
 *
 * Takes the next unused id from the counter, takes a node from the free list
 * and inserts it in the sorted used list with the voice's internal id as its
 * value, and links the voice to the node (offset 0x18). Returns the id, or
 * 0xFFFFFFFF if no node is free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EAEC (36 bytes)  vid_next_id
 * ROM: 0x8001ECE0 (276 bytes)  vidMakeNew
 */
#include "pp_rt.h"
#include "state.h"

static u32 pp_vid_next_id(void);
u32 pp_vidMakeNew(u32 state);

static u32 pp_vid_next_id(void)
{
    {
        u32 value;
        do
            {
                value = ({ u32 _t1 = 0x80050A4Cu; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
            }
        while (value == 4294967295u);
        return value;
    }
}

u32 pp_vidMakeNew(u32 state)
{
    {
        u32 current;
        u32 previous;
        u32 node;
        u32 key;
        key = pp_vid_next_id();
        previous = 0;
        for (current = LD(vid_list.head); current != 0; current = pp_ld_u32(current + 0 /*SequenceNode.next*/))
            {
                if (key < pp_ld_u32(current + 8 /*SequenceNode.key*/))
                    break;
                if (key == pp_ld_u32(current + 8 /*SequenceNode.key*/))
                    key = pp_vid_next_id();
                previous = current;
            }
        node = LD(vid_list.free_nodes);
        if (node == 0)
            return 4294967295u;
        if (ST(vid_list.free_nodes, pp_ld_u32(LD(vid_list.free_nodes) + 0 /*SequenceNode.next*/)) != 0)
            pp_st_u32(LD(vid_list.free_nodes) + 4 /*SequenceNode.previous*/, 0);
        if (previous == 0)
            ST(vid_list.head, node);
        else
            pp_st_u32(previous + 0 /*SequenceNode.next*/, node);
        pp_st_u32(node + 4 /*SequenceNode.previous*/, previous);
        pp_st_u32(node + 0 /*SequenceNode.next*/, current);
        if (current != 0)
            pp_st_u32(current + 4 /*SequenceNode.previous*/, node);
        pp_st_u32(node + 8 /*SequenceNode.key*/, key);
        pp_st_s32(node + 12 /*SequenceNode.value*/, (s32)pp_ld_u32(state + 96 /*VoiceState.identifier60*/));
        pp_st_u32(state + 24 /*VoiceState.entry18*/, node);
        return key;
    }
}

PPRet pp_thunk_vidMakeNew(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_vidMakeNew(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_vidMakeNew = { "vidMakeNew", 0x8001ECE0u, "i", 'i', 32, pp_thunk_vidMakeNew, 'g' };
