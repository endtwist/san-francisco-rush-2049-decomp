/*
 * voice_request_stop — queues a stop request for a voice from the voice table.
 *
 * Takes a voice handle (-1 is ignored). Its 24-byte entry sits in the table at
 * *0x80144C48, indexed by handle & 255; if the entry still holds that handle,
 * the function takes the head node of the node list 0x80146138, marks it
 * kind 2 pointing at the entry, sets the entry's third flag byte, zeroes the
 * entry's handle and hands the node to voice_request_post.
 *
 * voice_request_post (static, ROM 0x800953CC) either queues the node at the
 * tail of list 0x80146160, or, for a kind-2 node whose entry's second flag byte
 * is clear, recycles instead: every node already on 0x80146160 for the same
 * entry returns to 0x80146138, the entry's first flag byte and handle are
 * cleared, and the node itself returns to 0x80146138.
 *
 * ROM: 0x80095924 (184 bytes)  voice_request_stop
 * ROM: 0x800953CC  voice_request_post
 */
#include "pp_rt.h"

static void pp_voice_request_post(u32 node);
void pp_voice_request_stop(s32 handle);

static
void pp_voice_request_post(u32 node)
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

void pp_voice_request_stop(s32 handle)
{
    {
        s32 offset;
        u32 node;
        if (handle != -1)
            {
                offset = (handle & 255) * 24;
                if (handle == pp_ld_s32(pp_ld_u32(0x80144C48u) + (u32)offset * 1u + 8 * 1u))
                    {
                        node = pp_ld_u32(0x80146138u + 12 /*List.head*/);
                        pp_st_u8(node + 9 /*Node.busy*/, 0);
                        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146138u), pp_ai(node));
                        pp_st_u8(node + 8 /*Node.kind*/, 2);
                        pp_st_u32(node + 12 /*Node.entry*/, pp_ld_u32(0x80144C48u) + (u32)offset * 1u);
                        pp_st_s8(pp_ld_u32(node + 12 /*Node.entry*/) + 0 /*Entry.flags*/ + 2 * 1u, 1);
                        pp_st_s32(pp_ld_u32(node + 12 /*Node.entry*/) + 8 /*Entry.handle*/, 0);
                        pp_voice_request_post(node);
                    }
            }
    }
}

PPRet pp_thunk_voice_request_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_request_stop((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_request_stop = { "voice_request_stop", 0x80095924u, "i", 'v', 32, pp_thunk_voice_request_stop, 'g' };
