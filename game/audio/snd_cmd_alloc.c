/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : snd_cmd_alloc
 *   ROM addr : 0x80091B00   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_slot18_alloc/snd_cmd_alloc.c (byte-matched; lock src/blob/groups/frontier_slot18_alloc/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/snd_cmd_alloc.c (see docs/058). */
#include "pp_rt.h"

u32 pp_snd_cmd_alloc(void);

/* snd_cmd_alloc @ 0x80091B00: mechanically ported by port.py */
u32 pp_snd_cmd_alloc(void)
{
    {
        s32 i;
        for (i = 0; i < 128; i++)
            {
                if (pp_ld_s8(0x80142DD8u + (u32)i * 24u + 3 /*Slot18.f3*/) == 0)
                    {
                        pp_st_s8(0x80142DD8u + (u32)i * 24u + 3 /*Slot18.f3*/, 1);
                        pp_st_s16(0x80142DD8u + (u32)i * 24u + 0 /*Slot18.f0*/, -1);
                        return 0x80142DD8u + (u32)i * 24u;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_snd_cmd_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_cmd_alloc();
    return r;
}
const PPPortInfo pp_info_snd_cmd_alloc = { "snd_cmd_alloc", 0x80091B00u, "", 'i', 32, pp_thunk_snd_cmd_alloc, 'g' };
