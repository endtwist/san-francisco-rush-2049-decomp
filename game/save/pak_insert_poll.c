/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_insert_poll
 *   ROM addr : 0x800A43FC   size: 212 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A43FC.c (byte-matched; lock src/blob/func_800A43FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_insert_poll.c (see docs/058). */
#include "pp_rt.h"

void pp_pak_insert_poll(void);

/* pak_insert_poll @ 0x800A43FC: mechanically ported by port.py */
void pp_pak_insert_poll(void)
{
    {
        s32 i;
        if (pp_ld_s8(0x8011EAE0u))
            {
                for (i = 0; i < 4; i++)
                    {
                        if ((pp_ld_u8(0x80149440u + (u32)i * 4u + 2 /*OSContStatus.status*/) & 1) && !(pp_ld_u8(0x80149440u + (u32)i * 4u + 2 /*OSContStatus.status*/) & 2))
                            {
                                if (!pp_ld_s8(0x80144030u + (u32)i * 772u + 2 /*Pak772.inserted*/))
                                    {
                                        pp_st_s8(0x80144030u + (u32)i * 772u + 2 /*Pak772.inserted*/, 1);
                                    }
                            }
                        else
                            if (pp_ld_s8(0x80144030u + (u32)i * 772u + 2 /*Pak772.inserted*/))
                                {
                                    pp_st_s8(0x80144030u + (u32)i * 772u + 2 /*Pak772.inserted*/, 0);
                                    pp_st_s8(0x80144030u + (u32)i * 772u + 3 /*Pak772.changed*/, 1);
                                }
                    }
            }
    }
}

PPRet pp_thunk_pak_insert_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_insert_poll();
    return r;
}
const PPPortInfo pp_info_pak_insert_poll = { "pak_insert_poll", 0x800A43FCu, "", 'v', 32, pp_thunk_pak_insert_poll, 'g' };
