/*
 * name_entry_init — prepares the high-score name entry.
 *
 * For each human player (0x8014A108) clears the entry buffers (0x801424F0, 0x80143A50, 0x80144010, 0x80151AC0), copies the player's saved name (strcpy) into the entry and sets the entry flag array 0x80143F18; also sets 0x801148D4.
 *
 * ROM: 0x800F2888 (416 bytes)
 */
#include "pp_rt.h"

void pp_name_entry_init(void);

void pp_name_entry_init(void)
{
    {
        s32 i;
        s32 j;
        s32 k;
        u32 profile;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                profile = pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*.profile*/);
                if (pp_ld_s32(pp_ld_u32(profile) + 8 /*.unk08*/) == 0)
                    {
                        pp_st_s32(0x801424F0u + (u32)i * 4u, pp_ld_s32(0x801148D4u + pp_ld_u8(0x8014A118u + (u32)i * 76u + 1 /*.active*/) * 4u));
                    }
                else
                    {
                        pp_st_s32(0x801424F0u + (u32)i * 4u, (s32)profile);
                    }
                for (j = 0; j < 3; j++)
                    {
                        for (k = 0; k < 5; k++)
                            {
                                if (pp_ld_s8(0x80151AC0u + (u32)j * 5u + (u32)k * 1u) == i)
                                    {
                                        pp_st_s8(0x80143F18u + (u32)i * 1u, 1);
                                    }
                            }
                    }
                if (pp_ld_s8(0x80143F18u + (u32)i * 1u) == 0)
                    {
                        continue;
                    }
                if (pp_ld_s32(pp_ld_u32(profile) + 8 /*.unk08*/) == 0)
                    {
                        pp_st_s8(0x80143F18u + (u32)i * 1u, 1);
                        pp_st_s16(0x80144010u + (u32)i * 2u, -1);
                        if ((u32)pp_ld_s32(0x801424F0u + (u32)i * 4u) == 4294967295u)
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80143A50u + (u32)i * 13u), pp_ai(0), pp_ai(13));
                            }
                        else
                            {
                                pp_call_v(0x800A473Cu, "ii", "strcpy", 2, pp_ai(0x80143A50u + (u32)i * 13u), pp_ai(0x80151968u + (u32)pp_ld_s32(0x801424F0u + (u32)i * 4u) * 13u));
                            }
                        pp_st_s16(0x80144C40u + (u32)i * 2u, (s16)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(0x80143A50u + (u32)i * 13u)));
                    }
                else
                    {
                        pp_st_s8(0x80143F18u + (u32)i * 1u, 0);
                        pp_call_v(0x800A473Cu, "ii", "strcpy", 2, pp_ai(0x80143A50u + (u32)i * 13u), pp_ai(pp_ld_u32(profile) + 20 /*.name*/));
                    }
            }
    }
}

PPRet pp_thunk_name_entry_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_name_entry_init();
    return r;
}
const PPPortInfo pp_info_name_entry_init = { "name_entry_init", 0x800F2888u, "", 'v', 32, pp_thunk_name_entry_init, 'g' };
