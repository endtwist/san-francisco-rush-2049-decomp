/*
 * effect_entity_pool_init — initialises a 100-entry pool and looks up six textures.
 *
 * Sets up the pool at 0x8013F1E0 (memory at 0x8013C378, 100 entries of 88 bytes)
 * as a linked list, clears six words at 0x801392D8, and, when the byte at
 * 0x80156994 is set or the track index (0x8014978C) is at least 6, looks up six
 * texture names (the table at 0x80117480) in the resource banks and stores the
 * indices at 0x8013F380 (u16 each). Nothing in it tests a collision.
 *
 * ROM: 0x800B9194 (240 bytes)
 */
#include "pp_rt.h"

void pp_effect_entity_pool_init(void);

void pp_effect_entity_pool_init(void)
{
    {
        s32 i;
        {
            pp_st_u32(0x8013F1E0u + 12 /*Pool.mem*/, 0x8013C378u);
            pp_st_s32(0x8013F1E0u + 4 /*Pool.count*/, 100);
            pp_st_s32(0x8013F1E0u + 8 /*Pool.size*/, 88);
            pp_st_u8(0x8013F1E0u + 0 /*Pool.flag*/, 0);
        }
        ;
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai(0x8013F1E0u));
        for (i = 0; i < 6; i++)
            {
                pp_st_s32(0x801392D8u + (u32)i * 4u, 0);
            }
        if (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6)
            {
                for (i = 0; i < 6; i++)
                    {
                        pp_call_v(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai((u32)pp_ld_s32(0x80117480u + (u32)i * 4u)), pp_ai(0x8013F380u + (u32)i * 2u), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                    }
            }
    }
}

PPRet pp_thunk_effect_entity_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_entity_pool_init();
    return r;
}
const PPPortInfo pp_info_effect_entity_pool_init = { "effect_entity_pool_init", 0x800B9194u, "", 'v', 32, pp_thunk_effect_entity_pool_init, 'g' };
