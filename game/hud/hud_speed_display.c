/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : hud_speed_display
 *   ROM addr : 0x800C84FC   size: 572 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/hud_speed_display.c (byte-matched; lock src/blob/hud_speed_display.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/hud_speed_display.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A370C(u32 list);
static void pp_list_init(u32 list, s8 indirect, s8 doubly);
void pp_hud_speed_display(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);

static /* func_800A370C @ 0x800A370C: mechanically ported by port.py */
void pp_func_800A370C(u32 list)
{
    {
        pp_st_u32((list + 8 /*List.head*/), ((u32)(0)));
        pp_st_u32((list + 12 /*List.tail*/), ((u32)(0)));
        pp_st_u32((list + 4 /*List.count*/), ((u32)(0)));
    }
}

static /* list_init @ 0x00000000: mechanically ported by port.py */
void pp_list_init(u32 list, s8 indirect, s8 doubly)
{
    {
        pp_st_u8((list + 0 /*List.indirect*/), ((u8)(indirect)));
        pp_st_u8((list + 1 /*List.doubly*/), ((u8)(doubly)));
        pp_func_800A370C(list);
    }
}

/* hud_speed_display @ 0x800C84FC: mechanically ported by port.py */
void pp_hud_speed_display(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4)
{
    {
        s32 i;
        pp_list_init(0x80146170u, ((s8)(0)), ((s8)(1)));
        pp_list_init(0x80146188u, ((s8)(0)), ((s8)(1)));
        pp_list_init(0x801461B0u, ((s8)(0)), ((s8)(1)));
        pp_list_init(0x801461E8u, ((s8)(0)), ((s8)(1)));
        if (((numA > 0) && (numB > 0)))
            {
                pp_st_s32(0x80110268u, numA);
                pp_st_u32(0x8011025Cu, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(((s32)((((u32)(pp_ld_s32(0x80110268u))) * 60u)))))))));
                pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x8011025Cu))))), pp_ai((u32)(0)));
                for ((i = (s32)(0)); (i < pp_ld_s32(0x80110268u)); (i++))
                    {
                        pp_st_s8(((pp_ld_u32(0x8011025Cu) + (u32)(i) * 60u) + 8 /*.unk8*/), ((s8)(1)));
                        pp_st_s8(((pp_ld_u32(0x8011025Cu) + (u32)(i) * 60u) + 9 /*.unk9*/), ((s8)(0)));
                        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80146170u)), pp_ai((u32)(((pp_ld_u32(0x8011025Cu) + (u32)(i) * 60u) + 0 /*.link*/))), pp_ai((u32)(pp_ld_u32((0x80146170u + 8 /*List.head*/)))));
                    }
                pp_st_s32(0x8011026Cu, numB);
                pp_st_u32(0x80110260u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(((s32)((((u32)(pp_ld_s32(0x8011026Cu))) * 44u)))))))));
                pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x80110260u))))), pp_ai((u32)(0)));
                for ((i = (s32)(0)); (i < pp_ld_s32(0x8011026Cu)); (i++))
                    {
                        pp_st_s8(((pp_ld_u32(0x80110260u) + (u32)(i) * 44u) + 8 /*.unk8*/), ((s8)(1)));
                        pp_st_s8(((pp_ld_u32(0x80110260u) + (u32)(i) * 44u) + 9 /*.unk9*/), ((s8)(0)));
                        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x801461B0u)), pp_ai((u32)(((pp_ld_u32(0x80110260u) + (u32)(i) * 44u) + 0 /*.link*/))), pp_ai((u32)(pp_ld_u32((0x801461B0u + 8 /*List.head*/)))));
                    }
                pp_st_f32(0x80139318u, (0x1.1300000000000p+10f * arg2));
                pp_st_f32(0x8013C090u, arg3);
                pp_st_u8(0x801497E8u, ((u8)(arg4)));
            }
    }
}

PPRet pp_thunk_hud_speed_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_speed_display((s32)a[0].v.i, (s32)a[1].v.i, (f32)a[2].v.f, (f32)a[3].v.f, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_hud_speed_display = { "hud_speed_display", 0x800C84FCu, "iiffi", 'v', 32, pp_thunk_hud_speed_display, 'g' };
