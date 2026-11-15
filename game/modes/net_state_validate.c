/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : net_state_validate
 *   ROM addr : 0x800F2A28   size: 2728 bytes   image: game (0x80086A50)
 *   subsystem: multiplayer
 *   source   : SFRush2049-decomp/src/blob/net_state_validate.c (byte-matched; lock src/blob/net_state_validate.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/net_state_validate.c (see docs/058). */
#include "pp_rt.h"

void pp_net_state_validate(void);

/* net_state_validate @ 0x800F2A28: mechanically ported by port.py */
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
        if ((((s32)(pp_ld_s16(0x801164C0u))) == 1))
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 13); (j++))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                    }
            }
        else
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        (p = (u32)((0x8014A118u + (u32)(i) * 76u)));
                        (n0 = (s32)(0));
                        (n1 = (s32)(0));
                        (n2 = (s32)(0));
                        (n3 = (s32)(0));
                        if ((pp_ld_u32((pp_ld_u32((pp_ld_u32((p + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/)) == ((u32)(0))))
                            {
                                continue;
                            }
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 13); (j++))
                            {
                                if ((((s32)(j)) < 6))
                                    {
                                        pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(j) * 1u), ((s8)(1)));
                                    }
                                else
                                    {
                                        pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(j) * 1u), ((s8)(0)));
                                    }
                            }
                        for ((k = (s32)(0)); (k != 6); (k++))
                            {
                                (track = (u32)(((pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((p + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/)) + 0 /*.base*/)) + 140 /*.tracks*/) + (u32)(k) * 96u)));
                                (n0 = (s32)((s32)n0 + (s32)(((s32)pp_call_i(0x800B78A4u, "ii", "func_800B78A4", 2, pp_ai((u32)(((u32)((((s32)(pp_ld_u16((track + 92 /*.unk5C*/)))) & 255))))), pp_ai((u32)(((u8)(16)))))))));
                                (n1 = (s32)((s32)n1 + (s32)(((s32)pp_call_i(0x800B78A4u, "ii", "func_800B78A4", 2, pp_ai((u32)(((u32)((((s32)(pp_ld_u16((track + 92 /*.unk5C*/)))) & 65280))))), pp_ai((u32)(((u8)(16)))))))));
                            }
                        for ((k = (s32)(0)); (k != 4); (k++))
                            {
                                (cup = (u32)(((pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((p + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/)) + 0 /*.base*/)) + 1292 /*.cups*/) + (u32)(k) * 64u)));
                                (n2 = (s32)((s32)n2 + (s32)(((s32)pp_call_i(0x800B78A4u, "ii", "func_800B78A4", 2, pp_ai((u32)(((u32)((((s32)(pp_ld_u16((cup + 60 /*.unk3C*/)))) & 255))))), pp_ai((u32)(((u8)(16)))))))));
                                (n3 = (s32)((s32)n3 + (s32)(((s32)pp_call_i(0x800B78A4u, "ii", "func_800B78A4", 2, pp_ai((u32)(((u32)((((s32)(pp_ld_u16((cup + 60 /*.unk3C*/)))) & 65280))))), pp_ai((u32)(((u8)(16)))))))));
                            }
                        if ((n0 >= 48))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(6) * 1u), ((s8)(1)));
                            }
                        if ((n1 >= 24))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(7) * 1u), ((s8)(1)));
                            }
                        if ((n1 >= 36))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(8) * 1u), ((s8)(1)));
                            }
                        if ((n2 >= 32))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(9) * 1u), ((s8)(1)));
                            }
                        if ((n3 >= 16))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(10) * 1u), ((s8)(1)));
                            }
                        if ((n3 >= 24))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(11) * 1u), ((s8)(1)));
                            }
                        if (((((n0 >= 48) && (n1 >= 48)) && (n2 >= 32)) && (n3 >= 32)))
                            {
                                pp_st_s8(((0x80150E30u + (u32)(i) * 13u) + (u32)(12) * 1u), ((s8)(1)));
                            }
                    }
            }
        if ((((s32)(pp_ld_s16(0x801164C4u))) == 1))
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        if ((pp_ld_u32((pp_ld_u32((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/)) == ((u32)(0))))
                            {
                                continue;
                            }
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 8); (j++))
                            {
                                if (((((s32)(j)) == 6) || (((s32)(j)) == 7)))
                                    {
                                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(j) * 1u), ((s8)(0)));
                                    }
                                else
                                    {
                                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(j) * 1u), ((s8)(1)));
                                    }
                            }
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 9); (j++))
                            {
                                pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 5); (j++))
                            {
                                pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 6); (j++))
                            {
                                pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                    }
            }
        else
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        (sum = (s32)(0));
                        (data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/))));
                        if ((data == ((u32)(0))))
                            {
                                continue;
                            }
                        for ((k = (s32)(0)); (k < 12); (k++))
                            {
                                (sum = (s32)((s32)sum + (s32)(pp_ld_s32((((pp_ld_u32((data + 0 /*.base*/)) + 140 /*.tracks*/) + (u32)(k) * 96u) + 88 /*.unk58*/)))));
                            }
                        (sum = (s32)pp_div_s32((s32)sum, (s32)(10)));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(0) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(1) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(2) * 1u), ((s8)((sum >= 200))));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(3) * 1u), ((s8)((sum >= 200))));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(4) * 1u), ((s8)((sum >= 500))));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(5) * 1u), ((s8)((sum >= 500))));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(6) * 1u), ((s8)(0)));
                        pp_st_s8(((0x80150EB8u + (u32)(i) * 8u) + (u32)(7) * 1u), ((s8)(0)));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(0) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(1) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(2) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(3) * 1u), ((s8)((sum >= 250))));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(4) * 1u), ((s8)((sum >= 500))));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(5) * 1u), ((s8)((sum >= 800))));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(6) * 1u), ((s8)((sum >= 1200))));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(7) * 1u), ((s8)((sum >= 1600))));
                        pp_st_s8(((0x80150ED8u + (u32)(i) * 9u) + (u32)(8) * 1u), ((s8)((sum >= 2000))));
                        pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(0) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(1) * 1u), ((s8)((sum >= 300))));
                        pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(2) * 1u), ((s8)((sum >= 1200))));
                        pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(3) * 1u), ((s8)((sum >= 100))));
                        pp_st_s8(((0x80150F00u + (u32)(i) * 5u) + (u32)(4) * 1u), ((s8)((sum >= 600))));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(0) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(1) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(2) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(3) * 1u), ((s8)((sum >= 150))));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(4) * 1u), ((s8)((sum >= 400))));
                        pp_st_s8(((0x80150F40u + (u32)(i) * 6u) + (u32)(5) * 1u), ((s8)((sum >= 700))));
                    }
            }
        if ((((s32)(pp_ld_s16(0x801164C2u))) == 1))
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 19); (j++))
                            {
                                pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                    }
            }
        else
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        (total2 = (s32)(0));
                        (total = (s32)(0));
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 19); (j++))
                            {
                                pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(j) * 1u), ((s8)(0)));
                            }
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(0) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(1) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(2) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(3) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(14) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(6) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(7) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(8) * 1u), ((s8)(1)));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(9) * 1u), ((s8)(1)));
                        (data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/))));
                        if ((data == ((u32)(0))))
                            {
                                continue;
                            }
                        (cup2 = (u32)((pp_ld_u32((data + 0 /*.base*/)) + 1292 /*.cups*/)));
                        (stunt = (u32)((pp_ld_u32((data + 0 /*.base*/)) + 1548 /*.stunts*/)));
                        for ((k = (s32)(0)); (k < 4); (k++))
                            {
                                (total = (s32)((s32)total + (s32)(pp_ld_s32(((cup2 + (u32)(k) * 64u) + 12 /*.unk0C*/)))));
                            }
                        for ((q = (s32)(0)); (q < 8); (q++))
                            {
                                (total2 = (s32)((s32)total2 + (s32)(((s32)(pp_ld_u16(((stunt + (u32)(q) * 12u) + 8 /*.unk8*/)))))));
                            }
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(15) * 1u), ((s8)((total >= 100000))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(16) * 1u), ((s8)((total >= 250000))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(17) * 1u), ((s8)((total >= 500000))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(18) * 1u), ((s8)((total >= 1000000))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(10) * 1u), ((s8)((total2 >= 100))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(11) * 1u), ((s8)((total2 >= 250))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(12) * 1u), ((s8)((total2 >= 500))));
                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(13) * 1u), ((s8)((total2 >= 1000))));
                    }
            }
        if ((((s32)(pp_ld_s16(0x801164C2u))) == 1))
            {
                for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 4); (j++))
                            {
                                pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(j) * 1u), ((s8)(1)));
                            }
                    }
                if ((((s32)(pp_ld_s8(0x80156994u))) == 0))
                    {
                        pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(2) * 1u), ((s8)(0)));
                    }
            }
        else
            {
                (i = (s16)(((s16)(0))));
                if ((((s32)(i)) < ((s32)(pp_ld_s16(0x8014A108u)))))
                    {
                        do
                            {
                                (data4 = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*.ref*/)) + 0 /*.car*/)) + 44 /*.data*/))));
                                if ((data4 == ((u32)(0))))
                                    {
                                        continue;
                                    }
                                (base = (u32)(pp_ld_u32((data4 + 0 /*.base*/))));
                                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 4); (j++))
                                    {
                                        pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(j) * 1u), ((s8)(0)));
                                    }
                                pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(0) * 1u), ((s8)(1)));
                                if (((((((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(1) * 28u) + 2 /*.unk2*/)))) != 0) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(1) * 28u) + 4 /*.unk4*/)))) != 0)) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(1) * 28u) + 6 /*.unk6*/)))) != 0)) || (((s32)(pp_ld_s8((0x80150F7Cu + (u32)(1) * 1u)))) != 0)))
                                    {
                                        pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(1) * 1u), ((s8)(1)));
                                        pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(4) * 1u), ((s8)(1)));
                                    }
                                if ((((s32)(pp_ld_s8(0x80156994u))) == 0))
                                    {
                                        if (((((((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 2 /*.unk2*/)))) != 0) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 4 /*.unk4*/)))) != 0)) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 6 /*.unk6*/)))) != 0)) || (((s32)(pp_ld_s8((0x80150F7Cu + (u32)(3) * 1u)))) != 0)))
                                            {
                                                pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(3) * 1u), ((s8)(1)));
                                            }
                                    }
                                else
                                    {
                                        if (((((((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 2 /*.unk2*/)))) != 0) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 4 /*.unk4*/)))) != 0)) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(2) * 28u) + 6 /*.unk6*/)))) != 0)) || (((s32)(pp_ld_s8((0x80150F7Cu + (u32)(2) * 1u)))) != 0)))
                                            {
                                                pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(2) * 1u), ((s8)(1)));
                                                pp_st_s8(((0x80150DD8u + (u32)(i) * 19u) + (u32)(5) * 1u), ((s8)(1)));
                                            }
                                        if (((((((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(3) * 28u) + 2 /*.unk2*/)))) != 0) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(3) * 28u) + 4 /*.unk4*/)))) != 0)) || (((s32)(pp_ld_u16((((base + 1644 /*.modes*/) + (u32)(3) * 28u) + 6 /*.unk6*/)))) != 0)) || (((s32)(pp_ld_s8((0x80150F7Cu + (u32)(3) * 1u)))) != 0)))
                                            {
                                                pp_st_s8(((0x80150E88u + (u32)(i) * 4u) + (u32)(3) * 1u), ((s8)(1)));
                                            }
                                    }
                            }
                        while ((((s32)((++i))) < ((s32)(pp_ld_s16(0x8014A108u)))));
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
