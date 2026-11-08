/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : cpak_read
 *   ROM addr : 0x800B0180   size: 848 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/game_C119/cpak_read.native_contracts.c : cpak_read (attempt, slice)
 *   oracle   : PASS 98/98 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_cpak_read(s16 player);

/* cpak_read @ 0x800B0180: mechanically ported by port.py */
void pp_cpak_read(s16 player)
{
    {
        u32 car;
        u32 callback;
        u32 state;
        f32 elapsed;
        s16 i;
        (car = (u32)((0x80152818u + (u32)(player) * 952u)));
        (callback = (u32)((car + 272 /*.callbacks*/)));
        (elapsed = (f32)(((f32)((pp_div_u64(((((u64)(pp_ld_u32((0x80124F70u + (u32)(0) * 4u)))) * ((u64)(64)))), ((u64)(3000))))))));
        if ((pp_ld_f32(0x8002AFB4u) == 0x1.9000000000000p+5f))
            {
                pp_st_s8(0x80143F14u, ((s8)((elapsed < pp_ld_f32(0x80123C10u)))));
            }
        else
            if ((((s32)(pp_ld_s16(0x8014A108u))) >= 2))
                {
                    pp_st_s8(0x80143F14u, ((s8)((elapsed < pp_ld_f32(0x80123C14u)))));
                }
            else
                {
                    pp_st_s8(0x80143F14u, ((s8)((elapsed < pp_ld_f32(0x80123C18u)))));
                }
        if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(96))))
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(4)), pp_ai((u32)(0)), pp_ai((u32)(0)));
            }
        (state = (u32)((0x8014A250u + (u32)(player) * 2056u)));
        if ((((s32)(pp_ld_u16(((state + 1564 /*.effects*/) + (u32)(0) * 2u)))) == 2))
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(0)));
            }
        else
            if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(262144))))
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)));
                }
        if ((((s32)(pp_ld_u16(((state + 1564 /*.effects*/) + (u32)(1) * 2u)))) == 2))
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(1)), pp_ai((u32)(1)), pp_ai((u32)(0)));
            }
        else
            if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(524288))))
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(1)), pp_ai((u32)(0)), pp_ai((u32)(0)));
                }
        if ((((s32)(pp_ld_u16(((state + 1564 /*.effects*/) + (u32)(2) * 2u)))) == 2))
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(2)), pp_ai((u32)(1)), pp_ai((u32)(0)));
            }
        else
            if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(65536))))
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(2)), pp_ai((u32)(0)), pp_ai((u32)(0)));
                }
        if ((((s32)(pp_ld_u16(((state + 1564 /*.effects*/) + (u32)(3) * 2u)))) == 2))
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(3)), pp_ai((u32)(1)), pp_ai((u32)(0)));
            }
        else
            if ((pp_ld_u32((car + 232 /*.flags*/)) & ((u32)(131072))))
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(player)), pp_ai((u32)(3)), pp_ai((u32)(0)), pp_ai((u32)(0)));
                }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 21); ((i++), ({ u32 _o = callback; callback += 24u; _o; })))
            {
                if ((pp_ld_u32((callback + 20 /*C119Callback.function*/)) != ((u32)(0))))
                    {
                        pp_call_v((u32)(pp_ld_u32((callback + 20 /*C119Callback.function*/))), "ii", "indirect", 2, pp_ai((u32)(callback)), pp_ai((u32)(1)));
                    }
            }
        pp_call_v(0x800AFD5Cu, "i", "cpak_init", 1, pp_ai((u32)(((s32)(player)))));
    }
}

PPRet pp_thunk_cpak_read(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_cpak_read((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_cpak_read = { "cpak_read", 0x800B0180u, "i", 'v', 32, pp_thunk_cpak_read, 'g' };
