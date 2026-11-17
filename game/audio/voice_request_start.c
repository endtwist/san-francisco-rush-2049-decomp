/*
 * voice_request_start — starts a voice request and returns its handle.
 *
 * Arguments: a resource id (-1 returns -1), a value and a stream float. It
 * takes the first unused entry (flag byte 0 clear) among the 0x801460F4 24-byte
 * entries of the voice table at *0x80144C48, marks it in use with state -1, and
 * gives it the handle (counter << 8) | index, where the counter (0x80110288)
 * counts from 1 and wraps at 0xFFFFFF. With no free entry it returns -1.
 * Otherwise it takes a node from the back of the free list (the node at +12)
 * 0x80146138, makes it a kind-0 request for the entry with value and stream set
 * from the arguments, files it with voice_request_post and returns the handle.
 * Nothing here saves state.
 *
 * voice_request_post (static copy) files a request node. A kind-2 node whose
 * entry has flag byte 1 clear first moves every active node for the same entry
 * to the free list 0x80146138, clears the entry's flag byte 0 and handle, and
 * puts itself on the front of the free list. Any other node, and any kind-4
 * node, is put on the front of the active list 0x80146160.
 *
 * ROM: 0x80095D04 (436 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 */
#include "pp_rt.h"

static void pp_voice_request_post(u32 node);
s32 pp_voice_request_start(s32 resource, f32 value, f32 stream);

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

s32 pp_voice_request_start(s32 resource, f32 value, f32 stream)
{
    {
        u32 entry = 0;
        u32 submission;
        u32 i;
        if (resource == -1)
            return -1;
        for (i = 0; i < pp_ld_u32(0x801460F4u); i++)
            {
                if (pp_ld_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 0 * 1u) == 0)
                    {
                        pp_st_s32(pp_ld_u32(0x80144C48u) + i * 24u + 16 /*ResourceEntry24.state16*/, -1);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 0 * 1u, 1);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 1 * 1u, 0);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 2 * 1u, 0);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 3 * 1u, 0);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 4 * 1u, 0);
                        pp_st_s8(pp_ld_u32(0x80144C48u) + i * 24u + 0 /*ResourceEntry24.flags*/ + 5 * 1u, 0);
                        pp_st_s32(pp_ld_u32(0x80144C48u) + i * 24u + 8 /*ResourceEntry24.handle*/, (s32)((pp_ld_u32(0x80110288u) << 8) | i));
                        if (pp_ld_u32(0x80110288u) >= 16777215)
                            pp_st_u32(0x80110288u, 1);
                        else
                            pp_st_u32(0x80110288u, pp_ld_u32(0x80110288u) + 1);
                        entry = pp_ld_u32(0x80144C48u) + i * 24u;
                        break;
                    }
            }
        if (!entry)
            return -1;
        submission = pp_ld_u32(0x80146138u + 12 /*List.head*/);
        pp_st_u8(submission + 0 /*Submission24.prefix*/ + 9 /*Node.busy*/, 0);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146138u), pp_ai(submission + 0 /*Submission24.prefix*/));
        pp_st_u8(submission + 0 /*Submission24.prefix*/ + 8 /*Node.kind*/, 0);
        pp_st_u32(submission + 0 /*Submission24.prefix*/ + 12 /*Node.entry*/, entry);
        pp_st_s32(entry + 12 /*ResourceEntry24.resource*/, resource);
        pp_st_f32(submission + 0 /*Submission24.prefix*/ + 16 /*Node.value*/, value);
        pp_st_f32(submission + 20 /*Submission24.stream*/, stream);
        pp_voice_request_post(submission + 0 /*Submission24.prefix*/);
        return pp_ld_s32(entry + 8 /*ResourceEntry24.handle*/);
    }
}

PPRet pp_thunk_voice_request_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_request_start((s32)a[0].v.i, a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_start = { "voice_request_start", 0x80095D04u, "iff", 'i', 32, pp_thunk_voice_request_start, 'g' };
