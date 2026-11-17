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
 */
#include "pp_rt.h"

static void pp_voice_request_post(u32 node);
static u32 pp_voice_req_find(u32 entry);
void pp_voice_request_doppler_set(s32 handle, f32 value);

static void pp_voice_request_post(u32 node)
{
    {
        u32 entry;
        u32 cur;
        u32 next;
        if (pp_ld_u8(node + 8 /*Node.kind*/) != 4 && pp_ld_u8(node + 8 /*Node.kind*/) == 2 && pp_ld_s8(pp_ld_u32(node + 12 /*Node.entry*/) + 0 /*Entry.flags*/ + 1 * 1u) == 0)
            {
                entry = pp_ld_u32(node + 12 /*Node.entry*/);
                cur = pp_ld_u32(0x80146160u + 12 /*List.head*/);
                while (cur)
                    {
                        next = pp_ld_u32(cur + 4 /*Node.next*/);
                        if (entry == pp_ld_u32(cur + 12 /*Node.entry*/))
                            {
                                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146160u), pp_ai(cur));
                                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(cur), pp_ai(pp_ld_u32(0x80146138u + 8 /*List.tail*/)));
                                entry = pp_ld_u32(node + 12 /*Node.entry*/);
                            }
                        cur = next;
                    }
                pp_st_s8(entry + 0 /*Entry.flags*/ + 0 * 1u, 0);
                pp_st_s32(entry + 8 /*Entry.handle*/, 0);
                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146138u), pp_ai(node), pp_ai(pp_ld_u32(0x80146138u + 8 /*List.tail*/)));
            }
        else
            pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146160u), pp_ai(node), pp_ai(pp_ld_u32(0x80146160u + 8 /*List.tail*/)));
    }
}

static u32 pp_voice_req_find(u32 entry)
{
    {
        u32 p = pp_ld_u32(0x80146160u + 12 /*List.head*/);
        while (p)
            {
                if (entry == pp_ld_u32(p + 12 /*Node.entry*/) && pp_ld_u8(p + 8 /*Node.kind*/) == 3)
                    return p;
                p = pp_ld_u32(p + 4 /*Node.next*/);
            }
        return 0;
    }
}

void pp_voice_request_doppler_set(s32 handle, f32 value)
{
    {
        s32 offset;
        u32 node;
        if (handle != -1)
            {
                offset = (handle & 255) * 24;
                if (handle == pp_ld_s32(pp_ld_u32(0x80144C48u) + (u32)offset * 1u + 8 * 1u))
                    {
                        node = pp_voice_req_find((u32)offset * 1u + pp_ld_u32(0x80144C48u));
                        if (node == 0)
                            {
                                node = pp_ld_u32(0x80146138u + 12 /*List.head*/);
                                pp_st_u8(node + 9 /*Node.busy*/, 0);
                                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146138u), pp_ai(node));
                                pp_st_u8(node + 8 /*Node.kind*/, 3);
                                pp_st_f32(node + 16 /*Node.value*/, -2.0f);
                                pp_st_u32(node + 12 /*Node.entry*/, (u32)offset * 1u + pp_ld_u32(0x80144C48u));
                                pp_st_f32(node + 20 /*Node.stream*/, -2.0f);
                                pp_st_f32(node + 24 /*Node.priority*/, -2.0f);
                                pp_st_f32(node + 28 /*Node.route*/, value);
                                pp_voice_request_post(node);
                            }
                        else
                            pp_st_f32(node + 28 /*Node.route*/, value);
                    }
            }
    }
}

PPRet pp_thunk_voice_request_doppler_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_request_doppler_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_doppler_set = { "voice_request_doppler_set", 0x8009570Cu, "if", 'v', 32, pp_thunk_voice_request_doppler_set, 'g' };
