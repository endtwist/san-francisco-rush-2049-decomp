/*
 * net_state_validate — recomputes every local player's unlock tables from their loaded profile.
 *
 * Despite its name it validates no network state. For each local player it rebuilds the
 * tables of unlocked cars (13 per player), tracks (19), circuits (4), transmissions (8),
 * engines (9), tires (5) and frames (6) from the profile's saved data: collected-coin bit
 * counts per track and cup, the sum of per-track totals, cup scores and stunt scores
 * against thresholds. The ALL CARS (0x801164C0), ALL TRACKS (0x801164C2) and ALL PARTS
 * (0x801164C4) cheat values, when 1, set the whole table. A player whose profile is not
 * loaded is skipped. The same function exists in game/unlocks as unl_recompute.
 *
 * ROM: 0x800F2A28 (2728 bytes)
 */
#include "pp_rt.h"

void pp_net_state_validate(void);

/* net_state_validate @ 0x800F2A28 */
void pp_net_state_validate(void)
{
    {
        s16 i;
        s16 j;
        s32 k;
        s32 n0;
        s32 n1;
        s32 n2;
        s32 n3;
        u32 p;
        u32 track;
        u32 cup;
        s32 sum;
        u32 data;
        s32 total;
        s32 total2;
        u32 cup2;
        u32 stunt;
        s32 q;
        u32 data4;
        u32 base;
        s8 flag;
        if (pp_ld_s16(0x801164C0u) == 1)
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        for (j = 0; j < 13; j++)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + (u32)j * 1u, 1);
                            }
                    }
            }
        else
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        p = 0x8014A118u + (u32)i * 76u;
                        n0 = 0;
                        n1 = 0;
                        n2 = 0;
                        n3 = 0;
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(p + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/) == 0)
                            {
                                continue;
                            }
                        for (j = 0; j < 13; j++)
                            {
                                if (j < 6)
                                    {
                                        pp_st_s8(0x80150E30u + (u32)i * 13u + (u32)j * 1u, 1);
                                    }
                                else
                                    {
                                        pp_st_s8(0x80150E30u + (u32)i * 13u + (u32)j * 1u, 0);
                                    }
                            }
                        for (k = 0; k != 6; k++)
                            {
                                track = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(p + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/) + 0 /*.base*/) + 140 /*.tracks*/ + (u32)k * 96u;
                                n0 = n0 + (s32)pp_call_i(0x800B78A4u, "ii", "unl_bitcount", 2, pp_ai((u32)(pp_ld_u16(track + 92 /*.unk5C*/) & 255)), pp_ai(16));
                                n1 = n1 + (s32)pp_call_i(0x800B78A4u, "ii", "unl_bitcount", 2, pp_ai((u32)(pp_ld_u16(track + 92 /*.unk5C*/) & 65280)), pp_ai(16));
                            }
                        for (k = 0; k != 4; k++)
                            {
                                cup = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(p + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/) + 0 /*.base*/) + 1292 /*.cups*/ + (u32)k * 64u;
                                n2 = n2 + (s32)pp_call_i(0x800B78A4u, "ii", "unl_bitcount", 2, pp_ai((u32)(pp_ld_u16(cup + 60 /*.unk3C*/) & 255)), pp_ai(16));
                                n3 = n3 + (s32)pp_call_i(0x800B78A4u, "ii", "unl_bitcount", 2, pp_ai((u32)(pp_ld_u16(cup + 60 /*.unk3C*/) & 65280)), pp_ai(16));
                            }
                        if (n0 >= 48)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 6 * 1u, 1);
                            }
                        if (n1 >= 24)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 7 * 1u, 1);
                            }
                        if (n1 >= 36)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 8 * 1u, 1);
                            }
                        if (n2 >= 32)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 9 * 1u, 1);
                            }
                        if (n3 >= 16)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 10 * 1u, 1);
                            }
                        if (n3 >= 24)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 11 * 1u, 1);
                            }
                        if (n0 >= 48 && n1 >= 48 && n2 >= 32 && n3 >= 32)
                            {
                                pp_st_s8(0x80150E30u + (u32)i * 13u + 12 * 1u, 1);
                            }
                    }
            }
        if (pp_ld_s16(0x801164C4u) == 1)
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/) == 0)
                            {
                                continue;
                            }
                        for (j = 0; j < 8; j++)
                            {
                                if (j == 6 || j == 7)
                                    {
                                        pp_st_s8(0x80150EB8u + (u32)i * 8u + (u32)j * 1u, 0);
                                    }
                                else
                                    {
                                        pp_st_s8(0x80150EB8u + (u32)i * 8u + (u32)j * 1u, 1);
                                    }
                            }
                        for (j = 0; j < 9; j++)
                            {
                                pp_st_s8(0x80150ED8u + (u32)i * 9u + (u32)j * 1u, 1);
                            }
                        for (j = 0; j < 5; j++)
                            {
                                pp_st_s8(0x80150F00u + (u32)i * 5u + (u32)j * 1u, 1);
                            }
                        for (j = 0; j < 6; j++)
                            {
                                pp_st_s8(0x80150F40u + (u32)i * 6u + (u32)j * 1u, 1);
                            }
                    }
            }
        else
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        sum = 0;
                        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/);
                        if (data == 0)
                            {
                                continue;
                            }
                        for (k = 0; k < 12; k++)
                            {
                                sum = sum + pp_ld_s32(pp_ld_u32(data + 0 /*.base*/) + 140 /*.tracks*/ + (u32)k * 96u + 88 /*.unk58*/);
                            }
                        sum = pp_div_s32(sum, 10);
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 0 * 1u, 1);
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 1 * 1u, 1);
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 2 * 1u, (s8)(sum >= 200));
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 3 * 1u, (s8)(sum >= 200));
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 4 * 1u, (s8)(sum >= 500));
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 5 * 1u, (s8)(sum >= 500));
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 6 * 1u, 0);
                        pp_st_s8(0x80150EB8u + (u32)i * 8u + 7 * 1u, 0);
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 0 * 1u, 1);
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 1 * 1u, 1);
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 2 * 1u, 1);
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 3 * 1u, (s8)(sum >= 250));
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 4 * 1u, (s8)(sum >= 500));
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 5 * 1u, (s8)(sum >= 800));
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 6 * 1u, (s8)(sum >= 1200));
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 7 * 1u, (s8)(sum >= 1600));
                        pp_st_s8(0x80150ED8u + (u32)i * 9u + 8 * 1u, (s8)(sum >= 2000));
                        pp_st_s8(0x80150F00u + (u32)i * 5u + 0 * 1u, 1);
                        pp_st_s8(0x80150F00u + (u32)i * 5u + 1 * 1u, (s8)(sum >= 300));
                        pp_st_s8(0x80150F00u + (u32)i * 5u + 2 * 1u, (s8)(sum >= 1200));
                        pp_st_s8(0x80150F00u + (u32)i * 5u + 3 * 1u, (s8)(sum >= 100));
                        pp_st_s8(0x80150F00u + (u32)i * 5u + 4 * 1u, (s8)(sum >= 600));
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 0 * 1u, 1);
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 1 * 1u, 1);
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 2 * 1u, 1);
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 3 * 1u, (s8)(sum >= 150));
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 4 * 1u, (s8)(sum >= 400));
                        pp_st_s8(0x80150F40u + (u32)i * 6u + 5 * 1u, (s8)(sum >= 700));
                    }
            }
        if (pp_ld_s16(0x801164C2u) == 1)
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        for (j = 0; j < 19; j++)
                            {
                                pp_st_s8(0x80150DD8u + (u32)i * 19u + (u32)j * 1u, 1);
                            }
                    }
            }
        else
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        total2 = 0;
                        total = 0;
                        for (j = 0; j < 19; j++)
                            {
                                pp_st_s8(0x80150DD8u + (u32)i * 19u + (u32)j * 1u, 0);
                            }
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 0 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 1 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 2 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 3 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 14 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 6 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 7 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 8 * 1u, 1);
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 9 * 1u, 1);
                        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/);
                        if (data == 0)
                            {
                                continue;
                            }
                        cup2 = pp_ld_u32(data + 0 /*.base*/) + 1292 /*.cups*/;
                        stunt = pp_ld_u32(data + 0 /*.base*/) + 1548 /*.stunts*/;
                        for (k = 0; k < 4; k++)
                            {
                                total = total + pp_ld_s32(cup2 + (u32)k * 64u + 12 /*.unk0C*/);
                            }
                        for (q = 0; q < 8; q++)
                            {
                                total2 = total2 + pp_ld_u16(stunt + (u32)q * 12u + 8 /*.unk8*/);
                            }
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 15 * 1u, (s8)(total >= 100000));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 16 * 1u, (s8)(total >= 250000));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 17 * 1u, (s8)(total >= 500000));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 18 * 1u, (s8)(total >= 1000000));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 10 * 1u, (s8)(total2 >= 100));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 11 * 1u, (s8)(total2 >= 250));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 12 * 1u, (s8)(total2 >= 500));
                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 13 * 1u, (s8)(total2 >= 1000));
                    }
            }
        if (pp_ld_s16(0x801164C2u) == 1)
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        for (j = 0; j < 4; j++)
                            {
                                pp_st_s8(0x80150E88u + (u32)i * 4u + (u32)j * 1u, 1);
                            }
                    }
                if (pp_ld_s8(0x80156994u) == 0)
                    {
                        pp_st_s8(0x80150E88u + (u32)i * 4u + 2 * 1u, 0);
                    }
            }
        else
            {
                i = 0;
                if (i < pp_ld_s16(0x8014A108u))
                    {
                        do
                            {
                                data4 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*.ref*/) + 0 /*.car*/) + 44 /*.data*/);
                                if (data4 == 0)
                                    {
                                        continue;
                                    }
                                base = pp_ld_u32(data4 + 0 /*.base*/);
                                for (j = 0; j < 4; j++)
                                    {
                                        pp_st_s8(0x80150E88u + (u32)i * 4u + (u32)j * 1u, 0);
                                    }
                                pp_st_s8(0x80150E88u + (u32)i * 4u + 0 * 1u, 1);
                                if (pp_ld_u16(base + 1644 /*.modes*/ + 1 * 28u + 2 /*.unk2*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 1 * 28u + 4 /*.unk4*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 1 * 28u + 6 /*.unk6*/) != 0 || pp_ld_s8(0x80150F7Cu + 1 * 1u) != 0)
                                    {
                                        pp_st_s8(0x80150E88u + (u32)i * 4u + 1 * 1u, 1);
                                        pp_st_s8(0x80150DD8u + (u32)i * 19u + 4 * 1u, 1);
                                    }
                                if (pp_ld_s8(0x80156994u) == 0)
                                    {
                                        if (pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 2 /*.unk2*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 4 /*.unk4*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 6 /*.unk6*/) != 0 || pp_ld_s8(0x80150F7Cu + 3 * 1u) != 0)
                                            {
                                                pp_st_s8(0x80150E88u + (u32)i * 4u + 3 * 1u, 1);
                                            }
                                    }
                                else
                                    {
                                        if (pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 2 /*.unk2*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 4 /*.unk4*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 2 * 28u + 6 /*.unk6*/) != 0 || pp_ld_s8(0x80150F7Cu + 2 * 1u) != 0)
                                            {
                                                pp_st_s8(0x80150E88u + (u32)i * 4u + 2 * 1u, 1);
                                                pp_st_s8(0x80150DD8u + (u32)i * 19u + 5 * 1u, 1);
                                            }
                                        if (pp_ld_u16(base + 1644 /*.modes*/ + 3 * 28u + 2 /*.unk2*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 3 * 28u + 4 /*.unk4*/) != 0 || pp_ld_u16(base + 1644 /*.modes*/ + 3 * 28u + 6 /*.unk6*/) != 0 || pp_ld_s8(0x80150F7Cu + 3 * 1u) != 0)
                                            {
                                                pp_st_s8(0x80150E88u + (u32)i * 4u + 3 * 1u, 1);
                                            }
                                    }
                            }
                        while (++i < pp_ld_s16(0x8014A108u));
                        if (data4)
                            {
                            }
                    }
            }
    }
}

PPRet pp_thunk_net_state_validate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_net_state_validate();
    return r;
}
const PPPortInfo pp_info_net_state_validate = { "net_state_validate", 0x800F2A28u, "", 'v', 32, pp_thunk_net_state_validate, 'g' };
