/*
 * car_effects_update — per-frame effects of one car.
 *
 * Sets the byte at 0x80143F14 when the race clock value (u32 at 0x80124F70
 * scaled by 64/3000) is below a threshold, chosen from three floats according
 * to the 50.0 constant at 0x8002AFB4 and the player count. Then it starts
 * crash_effect_spawn for the car's four wheels (the wheel's effect state 2, or
 * the matching car flag bit) and for flag bits 0x60 (kind 4). It then calls the
 * car's callback slots (21 entries of 24 bytes at car+272) that have a
 * function set, and finishes with car_skids_update.
 *
 * ROM: 0x800B0180 (848 bytes)
 */
#include "pp_rt.h"

void pp_car_effects_update(s16 player);

/* cpak_read @ 0x800B0180 */
void pp_car_effects_update(s16 player)
{
    {
        u32 car;
        u32 callback;
        u32 state;
        f32 elapsed;
        s16 i;
        car = 0x80152818u + (u32)player * 952u;
        callback = car + 272 /*.callbacks*/;
        elapsed = (f32)pp_div_u64(pp_ld_u32(0x80124F70u + 0 * 4u) * (u64)64, 3000);
        if (pp_ld_f32(0x8002AFB4u) == 5.0e1f)
            {
                pp_st_s8(0x80143F14u, (s8)(elapsed < pp_ld_f32(0x80123C10u)));
            }
        else
            if (pp_ld_s16(0x8014A108u) >= 2)
                {
                    pp_st_s8(0x80143F14u, (s8)(elapsed < pp_ld_f32(0x80123C14u)));
                }
            else
                {
                    pp_st_s8(0x80143F14u, (s8)(elapsed < pp_ld_f32(0x80123C18u)));
                }
        if (pp_ld_u32(car + 232 /*.flags*/) & 96)
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(4), pp_ai(0), pp_ai(0));
            }
        state = 0x8014A250u + (u32)player * 2056u;
        if (pp_ld_u16(state + 1564 /*.effects*/ + 0 * 2u) == 2)
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(0), pp_ai(1), pp_ai(0));
            }
        else
            if (pp_ld_u32(car + 232 /*.flags*/) & 262144)
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(0), pp_ai(0), pp_ai(0));
                }
        if (pp_ld_u16(state + 1564 /*.effects*/ + 1 * 2u) == 2)
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(1), pp_ai(1), pp_ai(0));
            }
        else
            if (pp_ld_u32(car + 232 /*.flags*/) & 524288)
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(1), pp_ai(0), pp_ai(0));
                }
        if (pp_ld_u16(state + 1564 /*.effects*/ + 2 * 2u) == 2)
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(2), pp_ai(1), pp_ai(0));
            }
        else
            if (pp_ld_u32(car + 232 /*.flags*/) & 65536)
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(2), pp_ai(0), pp_ai(0));
                }
        if (pp_ld_u16(state + 1564 /*.effects*/ + 3 * 2u) == 2)
            {
                pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(3), pp_ai(1), pp_ai(0));
            }
        else
            if (pp_ld_u32(car + 232 /*.flags*/) & 131072)
                {
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)player), pp_ai(3), pp_ai(0), pp_ai(0));
                }
        for (i = 0; i < 21; i++, ({ u32 _o = callback; callback += 24u; _o; }))
            {
                if (pp_ld_u32(callback + 20 /*C119Callback.function*/) != 0)
                    {
                        pp_call_v(pp_ld_u32(callback + 20 /*C119Callback.function*/), "ii", "indirect", 2, pp_ai(callback), pp_ai(1));
                    }
            }
        pp_call_v(0x800AFD5Cu, "i", "car_skids_update", 1, pp_ai((u32)(s32)player));
    }
}

PPRet pp_thunk_car_effects_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_effects_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_effects_update = { "car_effects_update", 0x800B0180u, "i", 'v', 32, pp_thunk_car_effects_update, 'g' };
