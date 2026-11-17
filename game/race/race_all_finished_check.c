/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_all_finished_check
 *   ROM addr : 0x800E7DD0   size: 464 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E7DD0.c (byte-matched; lock src/blob/func_800E7DD0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_all_finished_check.c (see docs/058). */
#include "pp_rt.h"

s32 pp_race_all_finished_check(void);

/* race_all_finished_check @ 0x800E7DD0: mechanically ported by port.py */
s32 pp_race_all_finished_check(void)
{
    {
        s16 i;
        s32 n;
        s32 result;
        s16 idx;
        if (pp_ld_s8(0x80142760u) != 0 && pp_ld_s16(0x8014A108u) >= 2 && pp_ld_s32(0x80143F10u) != 0)
            {
                if (pp_ld_f32(0x801525F4u) > 0.0f)
                    {
                        pp_st_f32(0x801525F4u, pp_ld_f32(0x801525F4u) + pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x801525F4u) > 4.0f)
                            {
                                return 1;
                            }
                    }
                else
                    {
                        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                            {
                                if (pp_ld_s16(0x80152734u) == pp_ld_s8(0x8014A250u + (u32)i * 2056u + 2024 /*.unk7E8*/))
                                    {
                                        pp_st_f32(0x801525F4u, pp_ld_f32(0x8002EB94u));
                                    }
                            }
                    }
                return 0;
            }
        result = 1;
        if (pp_ld_s32(0x8014A110u) == 2)
            {
                n = 1;
            }
        else
            {
                n = pp_ld_s8(0x80152744u);
            }
        for (i = 0; i < n; i++)
            {
                idx = pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*.unk7C6*/);
                if (pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 1996 /*.unk7CC*/) == 2)
                    {
                        if (pp_ld_s8(0x80142760u) == 0 || pp_ld_s16(0x80152734u) == pp_ld_s8(0x8014A250u + (u32)idx * 2056u + 2024 /*.unk7E8*/))
                            {
                                if (pp_ld_f32(0x8014A250u + (u32)idx * 2056u + 1008 /*.unk3F0*/) > 5.0f)
                                    {
                                        result = 0;
                                        break;
                                    }
                            }
                    }
            }
        if (result != 0 && pp_ld_s32(0x8014A110u) == 4)
            {
                return pp_ld_s16(0x8015273Au);
            }
        return result;
    }
}

PPRet pp_thunk_race_all_finished_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_all_finished_check();
    return r;
}
const PPPortInfo pp_info_race_all_finished_check = { "race_all_finished_check", 0x800E7DD0u, "", 'i', 32, pp_thunk_race_all_finished_check, 'g' };
