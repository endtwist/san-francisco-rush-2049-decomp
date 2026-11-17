/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : voice_req_find
 *   ROM addr : 0x800956BC   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800956BC.c (byte-matched; lock src/blob/func_800956BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_req_find.c (see docs/058). */
#include "pp_rt.h"

u32 pp_voice_req_find(s32 key);

/* voice_req_find @ 0x800956BC: mechanically ported by port.py */
u32 pp_voice_req_find(s32 key)
{
    {
        u32 node;
        for (node = pp_ld_u32(0x80146160u + 12 /*.head*/); node != 0; node = pp_ld_u32(node + 4 /*Node.next*/))
            {
                if (pp_ld_s32(node + 12 /*Node.key*/) == key && pp_ld_u8(node + 8 /*Node.kind*/) == 3)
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
