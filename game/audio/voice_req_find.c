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
#include "state.h"
#include "records.h"

u32 pp_voice_req_find(s32 key);

u32 pp_voice_req_find(s32 key)
{
    {
        u32 node;
        for (node = LD(voice_req_active_list.tail); node != 0; node = LDR(heap_800A4CB8_1536, node, prev_link))
            {
                if (pp_ld_s32(node + 12 /*Node.key*/) == key && LDR(heap_800A4CB8_1536, node, kind) == 3)
                    return node;
            }
        return 0;
    }
}

PPRet pp_thunk_voice_req_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_voice_req_find((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_req_find = { "voice_req_find", 0x800956BCu, "i", 'i', 32, pp_thunk_voice_req_find, 'g' };
