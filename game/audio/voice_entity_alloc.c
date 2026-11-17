/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : voice_entity_alloc
 *   ROM addr : 0x800AED20   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800AED20.c (byte-matched; lock src/blob/func_800AED20.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_entity_alloc.c (see docs/058). */
#include "pp_rt.h"

u32 pp_voice_entity_alloc(void);

/* voice_entity_alloc @ 0x800AED20: mechanically ported by port.py */
u32 pp_voice_entity_alloc(void)
{
    {
        u32 sp1C;
        if (pp_ld_u32(0x801461B0u + 8 * 1u) == 0)
            {
                return 0;
            }
        sp1C = pp_ld_u32(0x801461B0u + 8 * 1u);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x801461B0u), pp_ai(pp_ld_u32(0x801461B0u + 8 * 1u)));
        pp_st_s8(sp1C + 8 * 1u, 0);
        return sp1C;
    }
}

PPRet pp_thunk_voice_entity_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_voice_entity_alloc();
    return r;
}
const PPPortInfo pp_info_voice_entity_alloc = { "voice_entity_alloc", 0x800AED20u, "", 'i', 32, pp_thunk_voice_entity_alloc, 'g' };
