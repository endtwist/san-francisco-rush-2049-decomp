/*
 * voice_request_surround_pan_set — queues an update of a voice's third parameter (the name
 * is not confirmed).
 *
 * `handle` selects a 24-byte entry (index handle & 255) of the voice table
 * whose address is at 0x80144C48; it is used only if the entry's handle (+8)
 * matches. If a pending request of kind 3 already exists for the entry (the
 * pending list is at 0x80146160) only its priority word (+24) is overwritten
 * with `value`. Otherwise a request node is taken from the free list 0x80146138,
 * set to kind 3 with the other three words (+16, +20, +28) at -2.0 ("unchanged")
 * and the value in +24, and queued by voice_request_post. Callers pass the
 * sound's third float parameter (default 0.0, clamped to -1..1 in
 * snd_start_cmd).
 *
 * ROM: 0x80095A24 (236 bytes)
 */
#include "pp_rt.h"

static void pp_voice_request_post(u32 node);
static u32 pp_voice_req_find(u32 entry);
void pp_voice_request_surround_pan_set(s32 handle, f32 value);

/* Queues a voice request node on the pending list 0x80146160. A kind 2 request for an entry whose flag byte +1 is 0 instead moves that entry's pending requests back to the free list 0x80146138 and clears the entry (ROM 0x800953CC). */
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

/* Finds the pending request of kind 3 for a voice entry, or 0 (ROM 0x800956BC). */
static
u32 pp_voice_req_find(u32 entry)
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

void pp_voice_request_surround_pan_set(s32 handle, f32 value)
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
                                pp_st_f32(node + 28 /*Node.route*/, -2.0f);
                                pp_st_f32(node + 24 /*Node.priority*/, value);
                                pp_voice_request_post(node);
                            }
                        else
                            pp_st_f32(node + 24 /*Node.priority*/, value);
                    }
            }
    }
}

PPRet pp_thunk_voice_request_surround_pan_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_request_surround_pan_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_surround_pan_set = { "voice_request_surround_pan_set", 0x80095A24u, "if", 'v', 32, pp_thunk_voice_request_surround_pan_set, 'g' };
