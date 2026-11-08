/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_setup_1
 *   ROM addr : 0x800BD2C8   size: 1884 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/race_setup_1.c (byte-matched; lock src/blob/race_setup_1.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_setup_1.c (see docs/058). */
#include "pp_rt.h"

void pp_race_setup_1(void);

/* race_setup_1 @ 0x800BD2C8: mechanically ported by port.py */
void pp_race_setup_1(void)
{
    {
        u32 palette_animation;
        u32 object_animation;
        u32 palette;
        u16 saved;
        s32 i;
        s32 offset;
        u32 object;
        if ((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) && (!pp_ld_s8(0x80156994u))))
            return;
        (palette_animation = (u32)(pp_ld_u32((0x8011A840u + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
        if ((palette_animation && pp_ld_u32((palette_animation + 0 /*PaletteAnimation20.owner*/))))
            {
                do
                    {
                        ({ u32 _t1 = (palette_animation + 12 /*PaletteAnimation20.delay*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                        if ((!((pp_ld_f32((palette_animation + 12 /*PaletteAnimation20.delay*/)) > 0x0.0p+0f))))
                            {
                                ({ u32 _t2 = (palette_animation + 12 /*PaletteAnimation20.delay*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)((((f32)(pp_ld_s16((palette_animation + 10 /*PaletteAnimation20.ticks*/)))) * 0x1.1111000000000p-5f)))); });
                                (palette = (u32)(pp_ld_u32(((palette_animation + 16 /*PaletteAnimation20.data*/) + 0 /*AnimatedData.palette*/))));
                                switch (((s32)(pp_ld_u8((palette_animation + 9 /*PaletteAnimation20.action*/)))))
                                    {
                                        case 0:
                                            (i = (s32)(((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))));
                                        (saved = (u16)(pp_ld_u16((palette + (u32)(i) * 2u))));
                                        for ((i--); (i >= ((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))))); (i--))
                                            pp_st_u16((palette + (u32)((i + 1)) * 2u), pp_ld_u16((palette + (u32)(i) * 2u)));
                                        pp_st_u16((palette + (u32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))) * 2u), saved);
                                        break;
                                        case 1:
                                            (i = (s32)(((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))))));
                                        (saved = (u16)(pp_ld_u16((palette + (u32)(i) * 2u))));
                                        for ((i++); (i <= ((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))); (i++))
                                            pp_st_u16((palette + (u32)((i - 1)) * 2u), pp_ld_u16((palette + (u32)(i) * 2u)));
                                        pp_st_u16((palette + (u32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))) * 2u), saved);
                                        break;
                                        case 2:
                                            (offset = (s32)((((((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/)))) - ((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))))) + ((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/))))) + 1)));
                                        for ((i = (s32)(((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))))); (i <= ((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))); (i++))
                                            {
                                                (saved = (u16)(pp_ld_u16((palette + (u32)(i) * 2u))));
                                                pp_st_u16((palette + (u32)(i) * 2u), pp_ld_u16((palette + (u32)((i + offset)) * 2u)));
                                                pp_st_u16((palette + (u32)((i + offset)) * 2u), saved);
                                            }
                                        break;
                                        case 3:
                                            (offset = (s32)((((((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/)))) - ((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))))) + ((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/))))) + 1)));
                                        for ((i = (s32)(((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))))); (i <= ((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))); (i++))
                                            {
                                                (saved = (u16)(pp_ld_u16((palette + (u32)(i) * 2u))));
                                                pp_st_u16((palette + (u32)(i) * 2u), pp_ld_u16((palette + (u32)((i + offset)) * 2u)));
                                                pp_st_u16((palette + (u32)((i + offset)) * 2u), pp_ld_u16((palette + (u32)(((i + offset) + offset)) * 2u)));
                                                pp_st_u16((palette + (u32)(((i + offset) + offset)) * 2u), saved);
                                            }
                                        break;
                                        case 6:
                                            pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 2)) * 2u), ((u16)(1985)));
                                        pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 1)) * 2u), ((u16)(10561)));
                                        pp_st_u16((palette + (u32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))) * 2u), ((u16)(10241)));
                                        pp_st_u8((palette_animation + 9 /*PaletteAnimation20.action*/), ((u8)(5)));
                                        pp_st_f32((palette_animation + 12 /*PaletteAnimation20.delay*/), 0x1.4000000000000p+3f);
                                        break;
                                        case 5:
                                            pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 2)) * 2u), ((u16)(321)));
                                        pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 1)) * 2u), ((u16)(65473)));
                                        pp_st_u16((palette + (u32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))) * 2u), ((u16)(10241)));
                                        pp_st_u8((palette_animation + 9 /*PaletteAnimation20.action*/), ((u8)(4)));
                                        pp_st_f32((palette_animation + 12 /*PaletteAnimation20.delay*/), 0x1.0000000000000p-1f);
                                        break;
                                        case 4:
                                            pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 2)) * 2u), ((u16)(321)));
                                        pp_st_u16((palette + (u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) + 1)) * 2u), ((u16)(10561)));
                                        pp_st_u16((palette + (u32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/))) * 2u), ((u16)(63489)));
                                        pp_st_u8((palette_animation + 9 /*PaletteAnimation20.action*/), ((u8)(6)));
                                        pp_st_f32((palette_animation + 12 /*PaletteAnimation20.delay*/), 0x1.5000000000000p+3f);
                                        break;
                                        case 7:
                                            if ((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) < 10))
                                                pp_st_u16((palette + (u32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/))) * 2u), ((u16)(61441)));
                                            else
                                                if ((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) >= 21))
                                                    {
                                                        for ((i = (s32)(0)); (i < 10); (i++))
                                                            pp_st_u16((palette + (u32)(i) * 2u), ((u16)(12421)));
                                                        pp_st_s8((palette_animation + 8 /*PaletteAnimation20.step*/), ((s8)((-1))));
                                                    }
                                        ({ u32 _t3 = (palette_animation + 8 /*PaletteAnimation20.step*/); s8 _o = pp_ld_s8(_t3); s8 _n = (s8)(_o + 1); pp_st_s8(_t3, _n); _o; });
                                        break;
                                        case 8:
                                            if ((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) == 0))
                                                pp_st_u16((palette + (u32)((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) + 7)) * 2u), ((u16)(52851)));
                                            else
                                                if ((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) < 8))
                                                    {
                                                        pp_st_u16((palette + (u32)((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) - 1)) * 2u), ((u16)(61761)));
                                                        pp_st_u16((palette + (u32)((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) + 7)) * 2u), ((u16)(52851)));
                                                    }
                                                else
                                                    if ((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) >= 23))
                                                        {
                                                            for ((i = (s32)(0)); (i < 7); (i++))
                                                                {
                                                                    pp_st_u16((palette + (u32)(i) * 2u), ((u16)(12289)));
                                                                    pp_st_u16((palette + (u32)((i + 7)) * 2u), ((u16)(4229)));
                                                                }
                                                            pp_st_u16((palette + (u32)(14) * 2u), ((u16)(4229)));
                                                            pp_st_s8((palette_animation + 8 /*PaletteAnimation20.step*/), ((s8)((-1))));
                                                        }
                                        ({ u32 _t4 = (palette_animation + 8 /*PaletteAnimation20.step*/); s8 _o = pp_ld_s8(_t4); s8 _n = (s8)(_o + 1); pp_st_s8(_t4, _n); _o; });
                                        break;
                                        case 9:
                                            ({ u32 _t5 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t5, (s16)((s32)pp_ld_s16(_t5) + (s32)((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) * pp_ld_s32(0x8002EB98u))))); });
                                        if ((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) < 0))
                                            ({ u32 _t6 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t6, (s16)((s32)pp_ld_s16(_t6) + (s32)(((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))); });
                                        else
                                            if ((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) >= ((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))
                                                ({ u32 _t7 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t7, (s16)((s32)pp_ld_s16(_t7) - (s32)(((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))); });
                                        pp_call_v(0x800BD104u, "iiiii", "camera_smooth_follow", 5, pp_ai((u32)(((u32)(palette)))), pp_ai((u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) >> 2))), pp_ai((u32)((-1))), pp_ai((u32)((-1))), pp_ai((u32)((-1))));
                                        break;
                                        case 10:
                                            ({ u32 _t8 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t8, (s16)((s32)pp_ld_s16(_t8) + (s32)((((s32)(pp_ld_s8((palette_animation + 8 /*PaletteAnimation20.step*/)))) * pp_ld_s32(0x8002EB98u))))); });
                                        if ((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) < 0))
                                            ({ u32 _t9 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t9, (s16)((s32)pp_ld_s16(_t9) + (s32)(((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))); });
                                        else
                                            if ((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) >= ((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))
                                                ({ u32 _t10 = (palette_animation + 4 /*PaletteAnimation20.first*/); pp_st_s16(_t10, (s16)((s32)pp_ld_s16(_t10) - (s32)(((s32)(pp_ld_s16((palette_animation + 6 /*PaletteAnimation20.last*/))))))); });
                                        pp_call_v(0x800BD104u, "iiiii", "camera_smooth_follow", 5, pp_ai((u32)(((u32)(palette)))), pp_ai((u32)((-1))), pp_ai((u32)((((s32)(pp_ld_s16((palette_animation + 4 /*PaletteAnimation20.first*/)))) >> 2))), pp_ai((u32)((-1))), pp_ai((u32)((-1))));
                                        break;
                                    }
                            }
                        ({ u32 _o = palette_animation; palette_animation += 20u; _o; });
                    }
                while (pp_ld_u32((palette_animation + 0 /*PaletteAnimation20.owner*/)));
            }
        (object_animation = (u32)(pp_ld_u32((0x8011A31Cu + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
        if ((object_animation && ((s32)(pp_ld_s16((object_animation + 0 /*ObjectAnimation20.count*/))))))
            {
                do
                    {
                        if ((!(((((!pp_ld_s8(0x80156994u)) && (((s32)(pp_ld_s8(0x8014978Cu))) >= 0)) && (((s32)(pp_ld_s8(0x8014978Cu))) < 6)) && (pp_ld_u32((object_animation + 16 /*ObjectAnimation20.frames*/)) == 0x8011905Cu)))))
                            {
                                ({ u32 _t11 = (object_animation + 8 /*ObjectAnimation20.delay*/); pp_st_f32(_t11, (f32)((f32)pp_ld_f32(_t11) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                                if ((pp_ld_f32((object_animation + 8 /*ObjectAnimation20.delay*/)) <= 0x0.0p+0f))
                                    {
                                        pp_st_f32((object_animation + 8 /*ObjectAnimation20.delay*/), pp_ld_f32((object_animation + 12 /*ObjectAnimation20.interval*/)));
                                        if (pp_ld_s16((object_animation + 4 /*ObjectAnimation20.direction*/)))
                                            {
                                                ({ u32 _t12 = (object_animation + 6 /*ObjectAnimation20.index*/); s16 _o = pp_ld_s16(_t12); s16 _n = (s16)(_o + 1); pp_st_s16(_t12, _n); _o; });
                                                if ((((s32)(pp_ld_s16((object_animation + 6 /*ObjectAnimation20.index*/)))) >= ((s32)(pp_ld_s16((object_animation + 0 /*ObjectAnimation20.count*/))))))
                                                    pp_st_s16((object_animation + 6 /*ObjectAnimation20.index*/), ((s16)(0)));
                                            }
                                        else
                                            {
                                                ({ u32 _t13 = (object_animation + 6 /*ObjectAnimation20.index*/); s16 _o = pp_ld_s16(_t13); s16 _n = (s16)(_o - 1); pp_st_s16(_t13, _n); _o; });
                                                if ((((s32)(pp_ld_s16((object_animation + 6 /*ObjectAnimation20.index*/)))) < 0))
                                                    pp_st_s16((object_animation + 6 /*ObjectAnimation20.index*/), ((s16)((((s32)(pp_ld_s16((object_animation + 0 /*ObjectAnimation20.count*/)))) - 1))));
                                            }
                                        (object = (u32)(pp_ld_u32(((pp_ld_u32((object_animation + 16 /*ObjectAnimation20.frames*/)) + (u32)(pp_ld_s16((object_animation + 2 /*ObjectAnimation20.object_index*/))) * 12u) + 4 /*AnimationFrame12.object*/))));
                                        if ((pp_ld_u32((object + 28 /*ObjectView.flags*/)) & ((u32)(134217728))))
                                            pp_st_u32((object + 24 /*ObjectView.commands*/), pp_ld_u32(((pp_ld_u32((object_animation + 16 /*ObjectAnimation20.frames*/)) + (u32)(pp_ld_s16((object_animation + 6 /*ObjectAnimation20.index*/))) * 12u) + 8 /*AnimationFrame12.commands*/)));
                                        else
                                            pp_call_v(0x800BD080u, "ii", "func_800BD080", 2, pp_ai((u32)(pp_ld_u32((object + 24 /*ObjectView.commands*/)))), pp_ai((u32)(pp_ld_u32(((pp_ld_u32((object_animation + 16 /*ObjectAnimation20.frames*/)) + (u32)(pp_ld_s16((object_animation + 6 /*ObjectAnimation20.index*/))) * 12u) + 8 /*AnimationFrame12.commands*/)))));
                                    }
                            }
                        ({ u32 _o = object_animation; object_animation += 20u; _o; });
                    }
                while (pp_ld_s16((object_animation + 0 /*ObjectAnimation20.count*/)));
            }
    }
}

PPRet pp_thunk_race_setup_1(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_setup_1();
    return r;
}
const PPPortInfo pp_info_race_setup_1 = { "race_setup_1", 0x800BD2C8u, "", 'v', 32, pp_thunk_race_setup_1, 'g' };
