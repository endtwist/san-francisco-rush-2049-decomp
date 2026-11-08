/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : playgame_state_change
 *   ROM addr : 0x800CA3B4   size: 2544 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_heap_parent_a15/group.c : playgame_state_change (attempt, whole)
 *   oracle   : PASS 52/52 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_PrevMaxPath(u32 dst, u32 dst_end, u32 clear_start, u32 clear_end, u32 loaded, u32 rom);
static void pp_InitMaxPath(void);
static void pp_display_enable(s32 arg0);
static void pp_audio_reverb_update(u32 arg1);
static void pp_func_80096288(s32 a, s32 b, s32 c);
static void pp_sound_update_channel(s32 force);
static s32 pp_func_80097694(s32 arg0, s8 arg1);
static s32 pp_audio_frame_sync(s32 kind, s32 skip, s32 async, s32 flag, u32 buf);
static void pp_speed_set(f32 blend, f32 amount, s8 first, s8 second);
static s32 pp_slot_state_setup(s32 selection);
void pp_playgame_state_change(void);

static /* PrevMaxPath @ 0x800A11E4: mechanically ported by port.py */
void pp_PrevMaxPath(u32 dst, u32 dst_end, u32 clear_start, u32 clear_end, u32 loaded, u32 rom)
{
    {
        u32 reserved;
        if ((((s32)(pp_ld_s8(loaded))) == 0))
            {
                (reserved = (u32)(pp_call_i(0x800A0FDCu, "ii", "NextMaxPath", 2, pp_ai((u32)(dst)), pp_ai((u32)(((s32)((u32)(((u32)(dst_end))) - (u32)(((u32)(dst)))) / 1))))));
                ((s32)pp_call_i(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(reserved)), pp_ai((u32)(0))));
                ((s32)pp_call_i(0x800026C0u, "iii", "inflate_decompress", 3, pp_ai((u32)(rom)), pp_ai((u32)(dst)), pp_ai((u32)(1))));
                pp_call_v(0x80008590u, "ii", "bzero", 2, pp_ai((u32)(clear_start)), pp_ai((u32)(((s32)((u32)(((u32)(clear_end))) - (u32)(((u32)(clear_start)))) / 1))));
                pp_st_s8(loaded, ((s8)(1)));
            }
    }
}

static /* InitMaxPath @ 0x800A1244: mechanically ported by port.py */
void pp_InitMaxPath(void)
{
    {
        pp_PrevMaxPath(((u32)(2151195648u)), ((u32)(2151396224u)), ((u32)(2151239536u)), ((u32)(2151265344u)), 0x8011ED04u, ((u32)(pp_ld_s32(0x8002B024u))));
    }
}

static /* display_enable @ 0x800C8FA4: mechanically ported by port.py */
void pp_display_enable(s32 arg0)
{
    {
        if (arg0)
            {
                if ((pp_ld_s32(0x801174C0u) == 0))
                    {
                        if (pp_ld_s8(0x8011ED04u))
                            {
                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                pp_audio_reverb_update(((u32)(2151195648u)));
                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                pp_st_s8(0x8011ED04u, ((s8)(0)));
                            }
                        pp_PrevMaxPath(((u32)(2151195648u)), ((u32)(2151396224u)), ((u32)(2151389776u)), ((u32)(2151394848u)), 0x8011ED00u, ((u32)(pp_ld_s32(0x8002B020u))));
                        pp_st_s32(0x801174C0u, 1);
                    }
            }
        else
            if (pp_ld_s32(0x801174C0u))
                {
                    if (pp_ld_s8(0x8011ED00u))
                        {
                            ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                            pp_audio_reverb_update(((u32)(2151195648u)));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                            pp_st_s8(0x8011ED00u, ((s8)(0)));
                        }
                    pp_st_s32(0x801174C0u, 0);
                }
    }
}

static /* audio_reverb_update @ 0x80095FD8: mechanically ported by port.py */
void pp_audio_reverb_update(u32 arg1)
{
    {
        u32 temp_v0_3;
        u32 temp_v0;
        u32 temp_a0;
        u32 temp_t7;
        u32 temp_t9;
        u32 temp_v0_2;
        u32 var_v0;
        (temp_v0 = (u32)(pp_call_i(0x80095F8Cu, "i", "func_80095F8C", 1, pp_ai((u32)(arg1)))));
        (temp_v0_2 = (u32)(pp_call_i(0x80095EF4u, "i", "func_80095EF4", 1, pp_ai((u32)(temp_v0)))));
        pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(((u32)(((u32)(((u32)(temp_v0_2))) + (u32)(32) * 1u))))), pp_ai((u32)(pp_ld_s32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((12)) * 1u))))))));
        (temp_v0_3 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((16)) * 1u)))))));
        if ((temp_v0_3 != ((u32)((((u32)(0)))))))
            {
                pp_st_s32(temp_v0_3, 0);
            }
        (temp_a0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((4)) * 1u)))))));
        if ((((temp_a0 != (((u32)(0))))) && ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_a0))) + (u32)((20)) * 1u))))))) == 0))))
            {
                (temp_t7 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_a0))) + (u32)((4)) * 1u)))))));
                pp_st_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((4)) * 1u)))), temp_t7);
                if ((temp_t7 != (((u32)(0)))))
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(temp_t7))) + (u32)((8)) * 1u)))), temp_v0_2);
                    }
                else
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((12)) * 1u)))), temp_v0_2);
                    }
                pp_st_s32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((12)) * 1u)))), ((s32)((((pp_ld_s32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((12)) * 1u))))) + pp_ld_s32(((u32)((((u32)(((u32)(temp_a0))) + (u32)((12)) * 1u)))))) + 32)))));
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(temp_a0)), pp_ai((u32)(32)));
            }
        (var_v0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((8)) * 1u)))))));
        pp_st_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((16)) * 1u)))), ((u32)((((u32)(0))))));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((20)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((21)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((22)) * 1u)))), ((s8)(0)));
        if ((((var_v0 != (((u32)(0))))) && ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_v0))) + (u32)((20)) * 1u))))))) == 0))))
            {
                (temp_t9 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((4)) * 1u)))))));
                pp_st_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((4)) * 1u)))), temp_t9);
                if ((temp_t9 != (((u32)(0)))))
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(temp_t9))) + (u32)((8)) * 1u)))), var_v0);
                    }
                else
                    {
                        pp_st_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((12)) * 1u)))), var_v0);
                    }
                pp_st_s32(((u32)((((u32)(((u32)(var_v0))) + (u32)((12)) * 1u)))), ((s32)((((pp_ld_s32(((u32)((((u32)(((u32)(var_v0))) + (u32)((12)) * 1u))))) + pp_ld_s32(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((12)) * 1u)))))) + 32)))));
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(temp_v0_2)), pp_ai((u32)(32)));
            }
    }
}

static /* func_80096288 @ 0x80096288: mechanically ported by port.py */
void pp_func_80096288(s32 a, s32 b, s32 c)
{
    {
        /* if (0) block dropped */
        if (c)
            {
            }
    }
}

static /* sound_update_channel @ 0x800B3D18: mechanically ported by port.py */
void pp_sound_update_channel(s32 force)
{
    {
        u32 b;
        u32 p;
        s32 i;
        u32 q;
        u32 r;
        s32 v;
        pp_func_80096288(pp_ld_s32(0x80149780u), 0, 0);
        (b = (u32)(pp_ld_u32((pp_ld_u32(((0x80156D44u + (u32)(pp_ld_s32(0x80149780u)) * 20u) + 0 /*.hdr*/)) + 0 /*.bank*/))));
        if ((force || (b != pp_ld_u32(0x801497F0u))))
            {
                pp_st_u32(0x801497F0u, b);
                pp_st_u32(0x80149800u, ((u32)((((u32)(((u32)(b))) + (u32)(16) * 1u)))));
                (p = (u32)(((u32)(((u32)(((u32)(b))) + (u32)(16) * 1u)) + (u32)((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/)))) * 12)) * 1u)));
                if ((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 10 /*Bank.f10*/)))) != 0))
                    {
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                            {
                                pp_st_u32(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 0 /*.ptr*/), p);
                                (p += (u32)(((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))) * 1u);
                            }
                    }
                for ((q = (u32)(0x80149878u)); (q < (0x80149878u + (u32)(256) * 2u)); ({ u32 _o = q; q += 2u; _o; }))
                    {
                        pp_st_s16(q, ((s16)((-1))));
                    }
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 12 /*Bank.f12*/))))); (i++))
                    {
                        pp_st_s16((0x80149878u + (u32)(pp_ld_u8(((pp_ld_u32(0x80149800u) + (u32)(i) * 12u) + 4 /*.id*/))) * 2u), ((s16)(i)));
                    }
            }
        if (force)
            {
                (v = (s32)(pp_ld_s32(((0x80151AE8u + (u32)(pp_ld_s32(0x801497A4u)) * 8u) + 0 /*.first*/))));
                (r = (u32)(0x80149820u));
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 11 /*Bank.f11*/))))); (i++))
                    {
                        pp_st_s32(({ u32 _o = r; r += 4u; _o; }), v);
                        (v = (s32)((s32)v + (s32)(36)));
                    }
                pp_st_s8(0x80149B60u, ((s8)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 4 /*Bank.f4*/)))));
                pp_st_u8(0x80149B70u, pp_ld_u8((pp_ld_u32(0x801497F0u) + 8 /*Bank.f8*/)));
            }
        pp_st_s32(0x80149B08u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 4 : 3));
        pp_st_s32(0x80149B28u, (((((s32)(pp_ld_u8((pp_ld_u32(0x801497F0u) + 1 /*Bank.mode*/)))) == 1)) ? 0 : 1));
    }
}

static /* func_80097694 @ 0x80097694: mechanically ported by port.py */
s32 pp_func_80097694(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 64); (i++))
            {
                if (((((pp_ld_u32(((0x80156D38u + (u32)(i) * 20u) + 12 /*ResSlot.p0C*/)) != ((u32)(0)))) && ((arg0 == ((s32)(pp_ld_u8(((0x80156D38u + (u32)(i) * 20u) + 6 /*ResSlot.type*/))))))) && ((((((s32)(arg1)) < 0)) || ((((s32)(arg1)) == ((s32)(pp_ld_s8(((0x80156D38u + (u32)(i) * 20u) + 5 /*ResSlot.f5*/))))))))))
                    {
                        return i;
                    }
            }
        return (-1);
    }
}

static /* audio_frame_sync @ 0x80097798: mechanically ported by port.py */
s32 pp_audio_frame_sync(s32 kind, s32 skip, s32 async, s32 flag, u32 buf)
{
    PP_FRAME(_fp, 8);
    {
        u32 r;
        s32 i;
        s32 slot;
        s32 res;
        if (((skip == 0) && (((res = (s32)(pp_func_80097694(kind, ((s8)(flag)))))) >= 0)))
            {
                (slot = (s32)(res));
                if ((((s32)(pp_ld_s8(((0x80156D38u + (u32)(slot) * 20u) + 3 /*ResSlot.f3*/)))) != 0))
                    {
                        ((s32)pp_call_i(0x800965BCu, "i", "entity_render_mode", 1, pp_ai((u32)(slot))));
                    }
                return slot;
            }
        (r = (u32)(0x80156D38u));
        for ((i = (s32)(0)); (i != 64); ((i++), ({ u32 _o = r; r += 20u; _o; })))
            {
                if ((pp_ld_u32((r + 12 /*ResSlot.p0C*/)) == ((u32)(0))))
                    {
                        pp_st_s8((r + 0 /*ResSlot.f0*/), ((s8)(0)));
                        pp_st_s8((r + 1 /*ResSlot.loaded*/), ((s8)(0)));
                        pp_st_s8((r + 2 /*ResSlot.f2*/), ((s8)(0)));
                        pp_st_s8((r + 4 /*ResSlot.f4*/), ((s8)(0)));
                        pp_st_u8((r + 6 /*ResSlot.type*/), ((u8)(kind)));
                        pp_st_s8((r + 5 /*ResSlot.f5*/), ((s8)(flag)));
                        if ((flag != 0))
                            {
                                pp_st_u32((r + 12 /*ResSlot.p0C*/), ((u32)(((s32)pp_call_i(0x800974ECu, "ii", "audio_task_complete", 2, pp_ai((u32)(buf)), pp_ai((u32)((((pp_ld_s32((0x8002E580u + (u32)(kind) * 4u)) + 31)) & (~31)))))))));
                            }
                        else
                            {
                                pp_st_u32((r + 12 /*ResSlot.p0C*/), ((u32)(((s32)pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((s32)(buf)))), pp_ai((u32)((((pp_ld_s32((0x8002E580u + (u32)(kind) * 4u)) + 31)) & (~31)))))))));
                            }
                        pp_st_s32(((u32)((((u32)(((u32)(r))) + (u32)(8) * 1u)))), ((s32)pp_call_i(0x8009731Cu, "i", "audio_buffer_sync", 1, pp_ai((u32)(((u32)(pp_ld_u32((r + 12 /*ResSlot.p0C*/)))))))));
                        ((s32)pp_call_i(0x800972C4u, "i", "func_800972C4", 1, pp_ai((u32)(i))));
                        (slot = (s32)(i));
                        goto done;
                    }
            }
        (slot = (s32)(res));
done:
        if ((async != 0))
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035440u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
                pp_st_s32(0x801569ACu, slot);
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80156BB0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(1))));
            }
        else
            {
                ((s32)pp_call_i(0x80097164u, "i", "func_80097164", 1, pp_ai((u32)(slot))));
            }
        return slot;
    }
}

static /* speed_set @ 0x800C9210: mechanically ported by port.py */
void pp_speed_set(f32 blend, f32 amount, s8 first, s8 second)
{
    {
        f32 var_f0;
        u32 temp_v0;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (temp_v0 = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(10)));
        if ((blend < 0x0.0p+0f))
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), 0x0.0p+0f);
            }
        else
            {
                if ((blend > 0x1.0000000000000p+0f))
                    {
                        (var_f0 = (f32)(0x1.0000000000000p+0f));
                    }
                else
                    {
                        (var_f0 = (f32)(blend));
                    }
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), var_f0);
            }
        if ((amount < 0x0.0p+0f))
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), 0x0.0p+0f);
            }
        else
            {
                pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), ((f32)(amount)));
            }
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((12)) * 1u)))), ((s8)(first)));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((13)) * 1u)))), ((s8)(second)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(temp_v0)), pp_ai((u32)(0))));
    }
}

static /* slot_state_setup @ 0x800B4200: mechanically ported by port.py */
s32 pp_slot_state_setup(s32 selection)
{
    {
        s32 temp_v0;
        s32 temp_v0_2;
        s32 temp_v0_3;
        s32 temp_v0_4;
        s8 temp_s3;
        (temp_s3 = (s8)(pp_ld_s8(0x80149DA0u)));
        pp_st_s8(0x80149DA0u, ((s8)(selection)));
        if ((selection != (-1)))
            {
                (temp_v0 = (s32)(pp_func_80097694((((s32)(pp_ld_s8(0x80149DA0u))) + 38), ((s8)((-1))))));
                pp_st_s32(0x80149780u, temp_v0);
                if ((temp_v0 < 0))
                    {
                        (temp_v0_2 = (s32)(pp_audio_frame_sync((((s32)(pp_ld_s8(0x80149DA0u))) + 38), 0, 0, 1, ((u32)(0)))));
                        pp_st_s32(0x80149780u, temp_v0_2);
                        ((s32)pp_call_i(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(temp_v0_2))));
                    }
                (temp_v0_3 = (s32)(pp_func_80097694((((s32)(pp_ld_s8(0x80149DA0u))) + 22), ((s8)((-1))))));
                pp_st_s32(0x801497A4u, temp_v0_3);
                if ((temp_v0_3 < 0))
                    {
                        (temp_v0_4 = (s32)(pp_audio_frame_sync((((s32)(pp_ld_s8(0x80149DA0u))) + 22), 0, 0, 0, ((u32)(pp_ld_s32(0x80114740u))))));
                        pp_st_s32(0x801497A4u, temp_v0_4);
                        ((s32)pp_call_i(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(temp_v0_4))));
                    }
                pp_sound_update_channel((((s32)(temp_s3)) != selection));
            }
        if ((selection == 0))
            {
                ((s32)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(1))));
            }
        return ((s32)(temp_s3));
    }
}

/* playgame_state_change @ 0x800CA3B4: mechanically ported by port.py */
void pp_playgame_state_change(void)
{
    {
        s32 spDC;
        s32 sp84;
        s32 sp6C;
        s32 sp54;
        u32 var_s0;
        s32 var_a2;
        s32 var_s0_2;
        s32 var_s0_3;
        s32 var_v1;
        s8 temp_v1;
        if ((pp_ld_s32(0x801174B4u) != pp_ld_s32(0x801174B8u)))
            {
                pp_call_v(0x800CA300u, "", "state_change_preprocess", 0);
                (var_v1 = (s32)(pp_ld_s32(0x801174B8u)));
                pp_st_s32(0x801174B4u, var_v1);
                if ((var_v1 & 1))
                    {
                        pp_st_u8(0x801461F8u, ((u8)(0)));
                        pp_st_u8(0x80146205u, ((u8)(0)));
                        pp_st_u8(0x80149414u, ((u8)(0)));
                        pp_st_u8(0x80149774u, ((u8)(0)));
                        pp_st_u8(0x80149794u, ((u8)(0)));
                        pp_st_u8(0x801497C4u, ((u8)(0)));
                        pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                        if ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) == 0))
                            {
                                pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai((u32)(32)), pp_ai((u32)(16)), pp_ai((u32)(16)), pp_ai((u32)(5)), pp_ai((u32)(64)), pp_af(0x1.0000000000000p+0f), pp_af(0x1.9000000000000p+7f), pp_ai((u32)(0)));
                                ((s32)pp_call_i(0x800C885Cu, "", "func_800C885C", 0));
                            }
                        pp_display_enable(1);
                        pp_st_s16(0x8014A108u, ((s16)(1)));
                        pp_st_u16(0x80151AD0u, ((u16)(1)));
                        pp_call_v(0x800C9BE0u, "", "init_state_begin", 0);
                        pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.e000000000000p+4f));
                        pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
                        pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
                        pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
                        ((s32)pp_call_i(0x800C9480u, "", "func_800C9480", 0));
                        (var_v1 = (s32)(pp_ld_s32(0x801174B4u)));
                        pp_st_s32(0x801174B8u, 2);
                    }
                else
                    {
                        if ((var_v1 & 2))
                            {
                                pp_call_v(0x800C90E0u, "", "player_cleanup_slots", 0);
                                pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                                if ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) == 0))
                                    {
                                        pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai((u32)(32)), pp_ai((u32)(16)), pp_ai((u32)(16)), pp_ai((u32)(5)), pp_ai((u32)(64)), pp_af(0x1.0000000000000p+0f), pp_af(0x1.9000000000000p+7f), pp_ai((u32)(0)));
                                        ((s32)pp_call_i(0x800C885Cu, "", "func_800C885C", 0));
                                    }
                                pp_speed_set((((f32)(pp_ld_s8(0x80146115u))) / 0x1.4000000000000p+3f), pp_ld_f32(0x80123FB4u), ((s8)(0)), ((s8)(1)));
                                pp_display_enable(1);
                                pp_call_v(0x800C937Cu, "", "resource_slots_clear_multiple", 0);
                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                                goto block_84;
                            }
                        if ((!((var_v1 & 1073741824))))
                            {
                                if ((var_v1 & 4))
                                    {
                                        pp_call_v(0x800C90E0u, "", "player_cleanup_slots", 0);
                                        pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                                        if ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) == 0))
                                            {
                                                pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai((u32)(32)), pp_ai((u32)(16)), pp_ai((u32)(16)), pp_ai((u32)(5)), pp_ai((u32)(64)), pp_af(0x1.0000000000000p+0f), pp_af(0x1.9000000000000p+7f), pp_ai((u32)(0)));
                                                ((s32)pp_call_i(0x800C885Cu, "", "func_800C885C", 0));
                                            }
                                        pp_speed_set((((f32)(pp_ld_s8(0x80146115u))) / 0x1.4000000000000p+3f), pp_ld_f32(0x80123FB8u), ((s8)(0)), ((s8)(1)));
                                        pp_display_enable(1);
                                        pp_call_v(0x800C937Cu, "", "resource_slots_clear_multiple", 0);
                                        if ((!((pp_ld_s32(0x801174BCu) & 8183744))))
                                            {
                                                (var_a2 = (s32)(0));
                                                if ((((s32)(pp_ld_s16(0x8014A108u))) > 0))
                                                    {
                                                        do
                                                            {
                                                                if ((pp_ld_u32(0x8014A160u) != ((u32)((((u32)(0)))))))
                                                                    {
                                                                        (spDC = (s32)(var_a2));
                                                                        ((s32)pp_call_i(0x800A3424u, "iii", "func_800A3424", 3, pp_ai((u32)(pp_ld_s32((pp_ld_u32(pp_ld_u32(0x8014A160u)) + 8 /*.unk8*/)))), pp_ai((u32)(0)), pp_ai((u32)(var_a2))));
                                                                    }
                                                                (var_a2 = (s32)((s32)var_a2 + (s32)(1)));
                                                            }
                                                        while ((var_a2 < ((s32)(pp_ld_s16(0x8014A108u)))));
                                                    }
                                            }
                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                                        if (((((((s32)(((s8)(pp_ld_u8(0x80156994u))))) != 0)) && (!((pp_ld_s32(0x801174BCu) & 8126464)))) && ((((s32)(((s8)(pp_ld_u8((0x80146108u + 14 /*.unk0E*/)))))) < 13))))
                                            {
                                                pp_speed_set((((f32)(pp_ld_s8(((u32)((((u32)(((u32)((0x80146108u)))) + (u32)((12)) * 1u))))))) / 0x1.4000000000000p+3f), pp_ld_f32(0x80123FBCu), ((s8)(1)), ((s8)(0)));
                                                pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                            }
                                        (var_v1 = (s32)(pp_ld_s32(0x801174B4u)));
                                        pp_st_u8(0x80151AD8u, ((u8)(0)));
                                    }
                                else
                                    {
                                        if ((var_v1 & 8))
                                            {
                                                (var_s0 = (u32)(pp_ld_u32(0x8012E6E0u)));
                                                if ((var_s0 != ((u32)((((u32)(0)))))))
                                                    {
                                                        do
                                                            {
                                                                ((s32)pp_call_i(0x800C7308u, "i", "object_render_cleanup", 1, pp_ai((u32)(((u32)(var_s0))))));
                                                                (var_s0 = (u32)(pp_ld_u32((pp_ld_u32((var_s0 + 0 /*D_8012E6E0_Node.next*/)) + 0 /*D_8012E6E0_Node.next*/))));
                                                            }
                                                        while ((var_s0 != ((u32)((((u32)(0)))))));
                                                    }
                                                pp_call_v(0x800C70BCu, "", "scene_cleanup_slots", 0);
                                                pp_call_v(0x800C90E0u, "", "player_cleanup_slots", 0);
                                                pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                                                if ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) == 0))
                                                    {
                                                        pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai((u32)(8)), pp_ai((u32)(8)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_af(0x1.0000000000000p+0f), pp_af(0x1.9000000000000p+7f), pp_ai((u32)(0)));
                                                    }
                                                pp_display_enable(0);
                                                if ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) != 0))
                                                    {
                                                        pp_InitMaxPath();
                                                    }
                                                goto block_84;
                                            }
                                        if ((var_v1 & 16))
                                            {
                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                                                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                                                goto block_84;
                                            }
                                        if ((var_v1 & 32))
                                            {
                                                (var_s0_2 = (s32)(0));
                                                if ((((s32)(pp_ld_s16(0x8014A108u))) > 0))
                                                    {
                                                        do
                                                            {
                                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(var_s0_2)), pp_ai((u32)(1)));
                                                                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)(var_s0_2)), pp_ai((u32)(1)));
                                                                (var_s0_2 = (s32)((s32)var_s0_2 + (s32)(1)));
                                                            }
                                                        while ((var_s0_2 < ((s32)(pp_ld_s16(0x8014A108u)))));
                                                    }
                                                if ((var_s0_2 < 4))
                                                    {
                                                        do
                                                            {
                                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(var_s0_2)), pp_ai((u32)(0)));
                                                                (var_s0_2 = (s32)((s32)var_s0_2 + (s32)(1)));
                                                            }
                                                        while ((var_s0_2 < 4));
                                                    }
                                                goto block_84;
                                            }
                                        if ((var_v1 & 64))
                                            {
                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                                pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                                                goto block_84;
                                            }
                                        if (((((((!((var_v1 & 512))) && (!((var_v1 & 1024)))) && (!((var_v1 & 2048)))) && (!((var_v1 & 4096)))) && (!((var_v1 & 8192)))) && (!((var_v1 & 134217728)))))
                                            {
                                                if ((var_v1 & 16384))
                                                    {
                                                        pp_audio_frame_sync(57, 0, 0, 0, ((u32)(0)));
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 256))
                                                    {
                                                        pp_audio_frame_sync(56, 0, 0, 0, ((u32)(0)));
                                                        (var_s0_3 = (s32)(0));
                                                        if ((((s32)(pp_ld_s16(0x8014A108u))) > 0))
                                                            {
                                                                do
                                                                    {
                                                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(var_s0_3)), pp_ai((u32)(1)));
                                                                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)(var_s0_3)), pp_ai((u32)(1)));
                                                                        (var_s0_3 = (s32)((s32)var_s0_3 + (s32)(1)));
                                                                    }
                                                                while ((var_s0_3 < ((s32)(pp_ld_s16(0x8014A108u)))));
                                                            }
                                                        if ((var_s0_3 < 4))
                                                            {
                                                                do
                                                                    {
                                                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(var_s0_3)), pp_ai((u32)(0)));
                                                                        (var_s0_3 = (s32)((s32)var_s0_3 + (s32)(1)));
                                                                    }
                                                                while ((var_s0_3 < 4));
                                                            }
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 128))
                                                    {
                                                        pp_audio_frame_sync(60, 0, 0, 0, ((u32)(0)));
                                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                                        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(0)), pp_ai((u32)(1)));
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 262144))
                                                    {
                                                        if ((((s32)(((s8)(pp_ld_u8(0x80114650u))))) == 0))
                                                            {
                                                                pp_call_v(0x800C70BCu, "", "scene_cleanup_slots", 0);
                                                                pp_call_v(0x800C90E0u, "", "player_cleanup_slots", 0);
                                                                pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                                                            }
                                                        pp_display_enable(0);
                                                        if ((((s32)(((s8)(pp_ld_u8(0x80114650u))))) == 0))
                                                            {
                                                                (temp_v1 = (s8)(((s8)(pp_ld_u8(0x80156994u)))));
                                                                if ((((((((s32)(temp_v1)) == 0)) && ((pp_ld_s32(0x8014A110u) != 6))) && ((pp_ld_s32(0x8014A110u) != 4))) && ((pp_ld_s32(0x8014A110u) != 5))))
                                                                    {
                                                                        pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai((u32)(8)), pp_ai((u32)(8)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_af(0x1.0000000000000p+0f), pp_af(0x1.9000000000000p+7f), pp_ai((u32)(0)));
                                                                    }
                                                                if ((((((s32)(temp_v1)) == 0)) && ((pp_ld_s32(0x8014A110u) == 6))))
                                                                    {
                                                                        pp_call_v(0x800C84FCu, "iiiii", "hud_speed_display", 5, pp_ai((u32)(5)), pp_ai((u32)(64)), pp_ai((u32)(1065353216)), pp_ai((u32)(1128792064)), pp_ai((u32)(0)));
                                                                    }
                                                                pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai((u32)(1)));
                                                            }
                                                        if ((((((pp_ld_s32(0x8014A110u) == 6)) || ((pp_ld_s32(0x8014A110u) == 4))) || ((pp_ld_s32(0x8014A110u) == 5))) || ((((s32)(((s8)(pp_ld_u8(0x80156994u))))) != 0))))
                                                            {
                                                                pp_InitMaxPath();
                                                            }
                                                        if ((((s32)(((s8)(pp_ld_u8(0x80114650u))))) == 0))
                                                            {
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(13))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(10))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(11))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(12))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(4))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(1))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(2))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(3))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(9))));
                                                                ((s32)pp_call_i(0x800B42F0u, "i", "object_create", 1, pp_ai((u32)(8))));
                                                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                                                (sp84 = (s32)(pp_slot_state_setup(5)));
                                                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                                                (sp6C = (s32)(pp_slot_state_setup(6)));
                                                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                                                (sp54 = (s32)(pp_slot_state_setup(7)));
                                                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                                            }
                                                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(0)));
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 16777216))
                                                    {
                                                        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)((-1))), pp_ai((u32)(1)));
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 8388608))
                                                    {
                                                        ((s32)pp_call_i(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(1)), pp_ai((u32)(0))));
                                                        pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai((u32)(1)));
                                                        goto block_84;
                                                    }
                                                if ((var_v1 & 536870912))
                                                    {
                                                        pp_call_v(0x800C70BCu, "", "scene_cleanup_slots", 0);
                                                        pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                                                        pp_audio_frame_sync(55, 0, 0, 0, ((u32)(0)));
block_84:
                                                        (var_v1 = (s32)(pp_ld_s32(0x801174B4u)));
                                                    }
                                            }
                                    }
                            }
                    }
                if ((var_v1 & 2080636926))
                    {
                        ((s32)pp_call_i(0x800A7480u, "iiiiiii", "func_800A7480", 7, pp_ai((u32)(1000)), pp_ai((u32)(999)), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 57 /*.unk39*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 58 /*.unk3A*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 59 /*.unk3B*/)))))), pp_ai((u32)(255)), pp_ai((u32)(0))));
                        ((s32)pp_call_i(0x800A7480u, "iiiiiii", "func_800A7480", 7, pp_ai((u32)(1000)), pp_ai((u32)(999)), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 57 /*.unk39*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 58 /*.unk3A*/)))))), pp_ai((u32)(((s32)(pp_ld_u8((0x80114658u + 59 /*.unk3B*/)))))), pp_ai((u32)(255)), pp_ai((u32)(1))));
                    }
            }
    }
}

PPRet pp_thunk_playgame_state_change(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_playgame_state_change();
    return r;
}
const PPPortInfo pp_info_playgame_state_change = { "playgame_state_change", 0x800CA3B4u, "", 'v', 32, pp_thunk_playgame_state_change, 'g' };
