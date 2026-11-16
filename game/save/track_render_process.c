/* gamecore/wave2/ui/overrides/track_render_process.c — HAND override (wave-2 ui).
 *   ROM addr : 0x800A377C   size: 3200 bytes
 *   started from: SFRush2049-decomp/cloud/work/bigfish/seeds/track_render_process.c : track_render_process (attempt, port.py slice)
 *   why: the ROM passes the slot index to func_800A3724 in a3 (IPA: andi a3,fp,0xff in the jal delay slot at 0x800A391C); the attempt called it with no argument, so the callee cleared slot record 0 instead of slot N (first diverging state: battle-session entry capture)
 *   why (2, docs/073 sec. 13; tools/port/regcheck.py CALLSIG fewer args): no_catchup 0x800A2D0C
 *     (signature "ii"; the ROM reads only a1) was called with no argument. ROM 0x800A4338
 *     `lw t0, 0x128(sp)`, 0x800A4340 `move a1, t0`, 0x800A4348 `jal 0x800A2D0C`: a1 = the
 *     pointer saved at sp+0x128 (the candidate's sp128). a0 (left over from func_800A1644)
 *     is not read by the ROM's no_catchup: passed as 0.
 *   why (3, docs/111, the first runs with a Controller Pak): the frame was 48 bytes, but the ROM keeps a
 *     whole OSPfs at sp+0x138 (memcpy of 0x68 bytes to _fp+8: it ran over the caller's frame); the
 *     "pfs->queue still 0 after osPfsInitPak -> NOPACK" test at 0x800A3A00 (lw t9, 0x13C(sp)) read a C
 *     local instead of the OSPfs, so every pak was NOPACK; the two pack-ID compares (0x800A3D68 /
 *     0x800A3EFC: sp+0x144 = pfs->id) used _fp+16 instead of _fp+20; the osRecvMesg message slots
 *     (ROM sp+0xFC.., outside the OSPfs) overlapped it. Frame 0x100: layout at the PP_FRAME line.
 *   why (4, docs/128): the same-pak note scan read the list head 0x80144D68 + 16 * port as a byte
 *     (ROM 0x800A3DC8 is lw): with a note open the scan walked from address 0x80 (C fault).
 * Fixed by hand against the ROM disassembly (tools/port2/ui/mipsdis.py track_render_process);
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_track_render_process(s32 arg0, s32 arg1);

/* track_render_process @ 0x800A377C: mechanically ported by port.py */
void pp_track_render_process(s32 arg0, s32 arg1)
{
    /* frame (docs/111): _fp+0 = ROM sp+0x130 (per-port flags, sp+0x135, sp+0x136), _fp+8 = sp+0x138 the
     * local OSPfs (0x68 bytes, to sp+0x1A0), _fp+0x70.. the osRecvMesg message slots (ROM sp+0xFC.. below
     * sp+0x130; their values are never read) */
    PP_FRAME(_fp, 0x100);
    {
        s32 sp1A8;
        s8 sp12F;
        s8 sp12E;
        u32 sp128;
        u32 sp84;
        u32 sp7C;
        s32 sp78;
        u32 sp74;
        u32 sp70;
        u32 sp6C;
        u32 sp68;
        u32 sp64;
        u32 sp60;
        u32 sp5C;
        u32 sp58;
        u32 sp54;
        u32 temp_a2;
        u32 var_t0;
        u32 temp_a1_2;
        s32 temp_a3;
        s32 temp_s0;
        s32 temp_t6;
        s32 temp_t9;
        s32 temp_t9_2;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_s0;
        s32 var_v0_2;
        u32 temp_a0;
        u32 temp_a1;
        u32 temp_v1;
        u32 var_s1;
        u32 var_s4;
        u32 var_v1;
        s8 var_s8;
        u32 var_v0;
        u32 var_v1_2;
        u32 var_t0_2;
        u32 temp_s0_2;
        u32 var_s0_2;
        u32 var_s1_2;
        pp_st_s8(((_fp + 0) + (u32)(6) * 1u), ((s8)(0)));
        pp_st_s8(((_fp + 0) + (u32)(5) * 1u), ((s8)(0)));
        if ((((s32)(pp_ld_s8(0x8011EAE0u))) == 0))
            {
                goto block_118;
            }
        (var_v1 = (u32)((_fp + 0)));
loop_2:
        (var_v1 += (u32)(1) * 1u);
        pp_st_s8(((u32)((((u32)(((u32)(var_v1))) + (u32)(((-1))) * 1u)))), ((s8)(0)));
        if ((((u32)(var_v1)) < ((u32)(((_fp + 0) + (u32)(4) * 1u)))))
            {
                goto loop_2;
            }
        ((s32)pp_call_i(0x8008A704u, "", "func_8008A704", 0));
        (var_s8 = (s8)(((s8)(0))));
loop_4:
        (temp_a3 = (s32)((((s32)(var_s8)) * 16)));
        if ((((s32)(pp_ld_s8(0x8011EAE8u))) < 0))
            {
                goto block_6;
            }
        if ((((s32)(var_s8)) != ((s32)(pp_ld_s8(0x8011EAE8u)))))
            {
                goto block_116;
            }
block_6:
        (var_s4 = (u32)(((u32)(((((s32)(var_s8)) * 772))) * 1u + (u32)(0x80144030u))));
        if ((((s32)(pp_ld_u8((((u32)(((u32)(0x80156CF0u))) + (u32)(temp_a3) * 1u))))) == 0))
            {
                goto block_9;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((2)) * 1u))))))) == 0))
            {
                goto block_9;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((3)) * 1u))))))) == 0))
            {
                goto block_24;
            }
block_9:
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((3)) * 1u)))), ((s8)(0)));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u))))))) == 0))
            {
                goto block_19;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(0)));
        pp_st_s32(((u32)((((u32)(((u32)(var_s4))) + (u32)((116)) * 1u)))), 0);
        (sp7C = (u32)(((_fp + 0) + (u32)(var_s8) * 1u)));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((6)) * 1u))))))) == 0))
            {
                goto block_12;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((6)) * 1u)))), ((s8)(0)));
        pp_st_s16(((u32)((((u32)(((u32)(var_s4))) + (u32)((128)) * 1u)))), ((s16)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((126)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((125)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((124)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(1)));
        goto block_116;
block_12:
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((10)) * 1u))))))) == 0))
            {
                goto block_14;
            }
        goto block_18;
block_14:
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((11)) * 1u))))))) != 0))
            {
                goto block_18;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((7)) * 1u))))))) == 0))
            {
                goto block_17;
            }
        goto block_18;
block_17:
        (sp74 = (u32)(var_s4));
        ((s32)pp_call_i(0x800A3640u, "i", "func_800A3640", 1, pp_ai((u32)(((s32)(var_s8))))));
        ((s32)pp_call_i(0x800A3724u, "i", "func_800A3724", 1, pp_ai((u32)(u8)(var_s8))));
block_18:
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((5)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(1)));
        goto block_116;
block_19:
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((4)) * 1u))))))) == 0))
            {
                goto block_116;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((10)) * 1u))))))) != 0))
            {
                goto block_116;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((11)) * 1u))))))) != 0))
            {
                goto block_116;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((7)) * 1u))))))) != 0))
            {
                goto block_116;
            }
        ((s32)pp_call_i(0x800A3640u, "i", "func_800A3640", 1, pp_ai((u32)(((s32)(var_s8))))));
        ((s32)pp_call_i(0x800A3724u, "i", "func_800A3724", 1, pp_ai((u32)(u8)(var_s8))));
        goto block_116;
block_24:
        (temp_v1 = (u32)(((_fp + 0) + (u32)(var_s8) * 1u)));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u))))))) == 0))
            {
                goto block_26;
            }
        goto block_116;
block_26:
        pp_st_s8(temp_v1, ((s8)(1)));
        (temp_a1 = (u32)(((u32)(var_s4) + (u32)(12) * 1u)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u)))), ((s8)(1)));
        (sp70 = (u32)(temp_a1));
        (sp78 = (s32)(temp_a3));
        (sp7C = (u32)(temp_v1));
        (sp12E = (s8)(((s8)(0))));
        (sp12F = (s8)(((s8)(0))));
        ((s32)pp_call_i(0x80007C68u, "iiii", "memcpy", 4, pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(temp_a1)), pp_ai((u32)(104)), pp_ai((u32)(temp_a3))));
loop_27:
        pp_st_s32(_fp + 12, 0);   /* ROM 0x800A39EC sw zero, 0x13C(sp): the local OSPfs's queue (+4) */
        (var_s0 = (s32)(((s32)pp_call_i(0x80009C10u, "iii", "osPfsInitPak", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(((s32)(var_s8))))))));
        if ((pp_ld_s32(_fp + 12) != 0))   /* osPfsInitPak set pfs->queue (it got past __osPfsGetStatus) */
            {
                goto block_29;
            }
        (var_s0 = (s32)(1));
block_29:
        pp_st_s32(((u32)((((u32)(((u32)(var_s4))) + (u32)((116)) * 1u)))), ((s32)pp_call_i(0x800A1E94u, "i", "func_800A1E94", 1, pp_ai((u32)(var_s0)))));
        if ((pp_ld_s32(((u32)((((u32)(((u32)(var_s4))) + (u32)((116)) * 1u))))) != 10))
            {
                goto block_56;
            }
        if ((((s32)pp_call_i(0x8000A194u, "iii", "osMotorStart", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(((s32)(var_s8)))))) != 0))
            {
                goto block_34;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((6)) * 1u))))))) != 0))
            {
                goto block_33;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((6)) * 1u)))), ((s8)(1)));
        goto block_116;
block_33:
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_34:
        if ((arg1 == 0))
            {
                goto block_36;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_36:
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
loop_37:
        pp_st_s8(0x8011EAE8u, var_s8);
        ((s32)pp_call_i((u32)(pp_ld_u32(0x80144008u)), "iiiiiii", "indirect", 7, pp_ai((u32)(var_s8)), pp_ai((u32)(10)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((_fp + 0) + (u32)(5) * 1u))), pp_ai((u32)(((_fp + 0) + (u32)(6) * 1u))), pp_ai((u32)(((u32)(0x8008A6A4u))))));
        pp_st_s8(0x8011EAE8u, ((s8)((-1))));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((1)) * 1u))))))) != 0))
            {
                goto block_41;
            }
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_40;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_40:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x70))), pp_ai((u32)(1))));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_41:
        if ((((s32)(pp_ld_s8(((_fp + 0) + (u32)(6) * 1u)))) == 0))
            {
                goto block_48;
            }
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_44;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_44:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x74))), pp_ai((u32)(1))));
        (temp_v0 = (s32)(((s32)pp_call_i(0x80009C10u, "iii", "osPfsInitPak", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(((s32)(var_s8))))))));
        (var_s0 = (s32)(temp_v0));
        if ((temp_v0 == 0))
            {
                goto block_56;
            }
        (temp_s0 = (s32)(((s32)pp_call_i(0x8000A2F0u, "i", "osMotorStop", 1, pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u)))))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
        if ((temp_s0 == 0))
            {
                goto block_47;
            }
        pp_st_s8(0x8011EAE8u, var_s8);
        ((s32)pp_call_i((u32)(pp_ld_u32(0x80144008u)), "iiiiiii", "indirect", 7, pp_ai((u32)(var_s8)), pp_ai((u32)(12)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((_fp + 0) + (u32)(5) * 1u))), pp_ai((u32)(((_fp + 0) + (u32)(6) * 1u))), pp_ai((u32)(((u32)((((u32)(0)))))))));
        pp_st_s8(0x8011EAE8u, ((s8)((-1))));
        goto loop_37;
block_47:
        pp_st_s8(0x8011EAE8u, var_s8);
        ((s32)pp_call_i((u32)(pp_ld_u32(0x80144008u)), "iiiiiii", "indirect", 7, pp_ai((u32)(var_s8)), pp_ai((u32)(13)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((_fp + 0) + (u32)(5) * 1u))), pp_ai((u32)(((_fp + 0) + (u32)(6) * 1u))), pp_ai((u32)(((u32)((((u32)(0)))))))));
        goto block_53;
block_48:
        if ((((s32)(pp_ld_s8(((_fp + 0) + (u32)(5) * 1u)))) == 0))
            {
                goto block_52;
            }
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_51;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_51:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x78))), pp_ai((u32)(1))));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((5)) * 1u)))), ((s8)(1)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_52:
        pp_st_s8(0x8011EAE8u, var_s8);
        ((s32)pp_call_i((u32)(pp_ld_u32(0x80144008u)), "iiiiiii", "indirect", 7, pp_ai((u32)(var_s8)), pp_ai((u32)(11)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((_fp + 0) + (u32)(5) * 1u))), pp_ai((u32)(((_fp + 0) + (u32)(6) * 1u))), pp_ai((u32)(((u32)((((u32)(0)))))))));
block_53:
        pp_st_s8(0x8011EAE8u, ((s8)((-1))));
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_55;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_55:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x7C))), pp_ai((u32)(1))));
        goto loop_27;
block_56:
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((6)) * 1u)))), ((s8)(0)));
        pp_st_s16(((u32)((((u32)(((u32)(var_s4))) + (u32)((128)) * 1u)))), ((s16)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((126)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((125)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((124)) * 1u)))), ((s8)(0)));
        if ((var_s0 != 2))
            {
                goto block_58;
            }
        pp_st_s32(((u32)((((u32)(((u32)(var_s4))) + (u32)((116)) * 1u)))), 0);
        goto block_60;
block_58:
        if ((var_s0 == 0))
            {
                goto block_60;
            }
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((5)) * 1u)))), ((s8)(1)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(0)));
        goto block_116;
block_60:
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((4)) * 1u))))))) != 0))
            {
                goto block_62;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((4)) * 1u)))), ((s8)(1)));
        goto block_77;
block_62:
        if ((((s32)pp_call_i(0x800A1910u, "iii", "func_800A1910", 3, pp_ai((u32)(((u32)(var_s4) + (u32)(24) * 1u))), pp_ai((u32)((_fp + 20))), pp_ai((u32)(32)))) != 0))
            {
                goto block_77;
            }
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        (sp6C = (u32)(((u32)(((u32)(var_s4) + (u32)(120) * 1u)))));
        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(sp70)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(104))));
        ((s32)pp_call_i(0x8000B240u, "ii", "osPfsFreeBlocks", 2, pp_ai((u32)(sp70)), pp_ai((u32)(sp6C))));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(1)));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((7)) * 1u))))))) != 0))
            {
                goto block_116;
            }
        (var_t0 = pp_ld_u32(0x80144D68u + (u32)sp78));   /* ROM 0x800A3DC8 lw t0, 0x4D68(t0): the port's note list head (a word; was a byte load, docs/128) */
        if ((var_t0 == ((u32)((((u32)(0)))))))
            {
                goto block_75;
            }
loop_65:
        (temp_a2 = (u32)(((u32)(pp_ld_u32(var_t0)))));
        (temp_a1_2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_a2))) + (u32)((72)) * 1u)))))));
        if ((temp_a1_2 != ((u32)((((u32)(0)))))))
            {
                goto block_67;
            }
        goto block_71;
block_67:
        (var_v0 = (u32)(((u32)(0))));
        (temp_a0 = (u32)(((0x80144030u) + (u32)((((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_a2))) + (u32)((16)) * 1u))))))) * 772)) + ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_a2))) + (u32)((17)) * 1u))))))) * 40)))) * 1u)));
        (var_v1_2 = (u32)(((u32)((pp_ld_s32(temp_a1_2) + pp_ld_s32(((u32)((((u32)(((u32)(temp_a2))) + (u32)((64)) * 1u))))))))));
        if ((((s32)(pp_ld_u16(((u32)((((u32)(((u32)(temp_a0))) + (u32)((136)) * 1u))))))) == 0))
            {
                goto block_71;
            }
loop_68:
        if ((((s32)(pp_ld_u8(var_v1_2))) == 0))
            {
                goto block_70;
            }
        (var_v0_2 = (s32)(1));
        goto block_72;
block_70:
        (var_v0 = (u32)((u32)var_v0 + (u32)(((u32)(1)))));
        (var_v1_2 += (u32)(1) * 1u);
        if ((var_v0 < ((u32)(((u16)(pp_ld_u16(((u32)((((u32)(((u32)(temp_a0))) + (u32)((136)) * 1u)))))))))))
            {
                goto loop_68;
            }
block_71:
        (var_v0_2 = (s32)(0));
block_72:
        if ((var_v0_2 == 0))
            {
                goto block_74;
            }
        pp_st_s8(((u32)((((u32)(((u32)(((((u32)(var_s4) + (u32)(((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_a2))) + (u32)((17)) * 1u))))))) * 40))) * 1u)))))) + (u32)((133)) * 1u)))), ((s8)(1)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((11)) * 1u)))), ((s8)(1)));
block_74:
        (var_t0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(var_t0)))) + (u32)((0)) * 1u)))))));
        if ((var_t0 != ((u32)((((u32)(0)))))))
            {
                goto loop_65;
            }
block_75:
        (sp12E = (s8)(((s8)(1))));
        goto block_96;
block_77:
        (sp1A8 = (s32)(0));
loop_78:
        if ((((s32)(var_s8)) == sp1A8))
            {
                goto block_90;
            }
        (var_s0_2 = (u32)(((u32)(((u32)(((sp1A8 * 772))) * 1u + (u32)(0x80144030u))))));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((4)) * 1u))))))) == 0))
            {
                goto block_90;
            }
        if ((((s32)pp_call_i(0x800A1910u, "iii", "func_800A1910", 3, pp_ai((u32)((_fp + 20))), pp_ai((u32)(((u32)(((u32)(var_s0_2))) + (u32)(24) * 1u))), pp_ai((u32)(32)))) != 0))
            {
                goto block_90;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((4)) * 1u))))))) == 0))
            {
                goto block_83;
            }
        (sp12F = (s8)(((s8)(1))));
        goto block_94;
block_83:
        (sp6C = (u32)(((u32)(((u32)(var_s4) + (u32)(120) * 1u)))));
        (sp68 = (u32)(((u32)(((u32)(sp78) * 1u + (u32)(((u32)(0x80144D60u))))))));
        (var_s1 = (u32)(((u32)(((u32)(((sp1A8 * 16))) * 1u + (u32)(((u32)(0x80144D60u))))))));
        (sp5C = (u32)(((u32)(var_s4) + (u32)(132) * 1u)));
        (sp54 = (u32)(((_fp + 0) + (u32)(sp1A8) * 1u)));
        (sp58 = (u32)(((u32)(((u32)(((u32)(var_s0_2))) + (u32)(132) * 1u)))));
block_84:
        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(sp70)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(104))));
        ((s32)pp_call_i(0x8000B240u, "ii", "osPfsFreeBlocks", 2, pp_ai((u32)(sp70)), pp_ai((u32)(sp6C))));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(1)));
        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(sp68)), pp_ai((u32)(var_s1)), pp_ai((u32)(16))));
        pp_st_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((8)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((12)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(var_s1))) + (u32)((4)) * 1u)))), 0);
        (var_t0_2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(sp68))) + (u32)((8)) * 1u)))))));
        if ((var_t0_2 == ((u32)((((u32)(0)))))))
            {
                goto block_86;
            }
loop_85:
        pp_st_s8(((u32)((((u32)(((u32)(pp_ld_u32(var_t0_2)))) + (u32)((16)) * 1u)))), var_s8);
        (var_t0_2 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(var_t0_2)))) + (u32)((0)) * 1u)))))));
        if ((var_t0_2 != ((u32)((((u32)(0)))))))
            {
                goto loop_85;
            }
block_86:
        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(sp5C)), pp_ai((u32)(sp58)), pp_ai((u32)(640))));
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((4)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((9)) * 1u)))), ((s8)(0)));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((1)) * 1u))))))) == 0))
            {
                goto block_89;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((5)) * 1u))))))) != 0))
            {
                goto block_89;
            }
        pp_st_s8(((u32)((((u32)(((u32)(var_s0_2))) + (u32)((3)) * 1u)))), ((s8)(1)));
block_89:
        pp_st_s8(sp54, ((s8)(1)));
        goto block_91;
block_90:
        (temp_t9 = (s32)((sp1A8 + 1)));
        (sp1A8 = (s32)(temp_t9));
        if ((temp_t9 != 4))
            {
                goto loop_78;
            }
block_91:
        if ((sp1A8 < 4))
            {
                goto block_116;
            }
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((7)) * 1u))))))) == 0))
            {
                goto block_94;
            }
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_94:
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((10)) * 1u))))))) == 0))
            {
                goto block_96;
            }
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        goto block_116;
block_96:
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
        if ((((s32)pp_call_i(0x800A21A4u, "ii", "track_collision_setup", 2, pp_ai((u32)(((s32)(var_s8)))), pp_ai((u32)(0)))) != 0))
            {
                goto block_100;
            }
        pp_st_s8(((u32)((((u32)(((u32)(sp7C))) + (u32)((0)) * 1u)))), ((s8)(0)));
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_99;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_99:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x80))), pp_ai((u32)(1))));
        goto block_116;
block_100:
        if ((((s32)(pp_ld_s8(0x8011194Cu))) != 0))
            {
                goto block_102;
            }
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        ((s32)pp_call_i(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
block_102:
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0x84))), pp_ai((u32)(1))));
        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((8)) * 1u))))))) == 0))
            {
                goto block_105;
            }
        if ((((s32)(sp12E)) != 0))
            {
                goto block_105;
            }
        (sp12F = (s8)(((s8)(0))));
        (sp12E = (s8)(((s8)(0))));
        goto loop_27;
block_105:
        if ((((s32)(sp12E)) != 0))
            {
                goto block_116;
            }
        (sp6C = (u32)(((u32)(((u32)(var_s4) + (u32)(120) * 1u)))));
        (sp74 = (u32)(var_s4));
        ((s32)pp_call_i(0x800A3640u, "i", "func_800A3640", 1, pp_ai((u32)(((s32)(var_s8))))));
        if ((((s32)(sp12F)) == 0))
            {
                goto block_108;
            }
        (sp68 = (u32)(((u32)(((u32)(sp78) * 1u + (u32)(((u32)(0x80144D60u))))))));
        (var_s1 = (u32)(((u32)(((u32)(((sp1A8 * 16))) * 1u + (u32)(((u32)(0x80144D60u))))))));
        (var_s0_2 = (u32)(((u32)(((u32)(((sp1A8 * 772))) * 1u + (u32)(0x80144030u))))));
        (sp54 = (u32)(((_fp + 0) + (u32)(sp1A8) * 1u)));
        (sp5C = (u32)(((u32)(var_s4) + (u32)(132) * 1u)));
        (sp58 = (u32)(((u32)(((u32)(((u32)(var_s0_2))) + (u32)(132) * 1u)))));
        goto block_84;
block_108:
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((9)) * 1u)))), ((s8)(1)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((10)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s4))) + (u32)((11)) * 1u)))), ((s8)(0)));
        (sp1A8 = (s32)(0));
        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(sp70)), pp_ai((u32)(((_fp + 0) + (u32)(8) * 1u))), pp_ai((u32)(104))));
        ((s32)pp_call_i(0x8000B240u, "ii", "osPfsFreeBlocks", 2, pp_ai((u32)(sp70)), pp_ai((u32)(sp6C))));
        (sp78 = (s32)(((s32)(((u32)(var_s4) + (u32)(140) * 1u)))));
        (var_s1_2 = (u32)(((u32)(((u32)(((((s32)(var_s8)) * 772))) * 1u + (u32)(0x80144030u))))));
        (sp7C = (u32)(var_s4));
loop_109:
        (temp_v0_2 = (s32)(((s32)pp_call_i(0x8000A520u, "iii", "osPfsDeleteFile", 3, pp_ai((u32)(sp70)), pp_ai((u32)(sp1A8)), pp_ai((u32)(sp78))))));
        if ((temp_v0_2 == 0))
            {
                goto block_111;
            }
        pp_st_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((140)) * 1u)))), 0);
block_111:
        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((132)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((133)) * 1u)))), ((s8)(0)));
        pp_st_s8(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((134)) * 1u)))), ((s8)(0)));
        pp_st_s16(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((136)) * 1u)))), ((s16)(((((u32)(((((((u32)(((pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((140)) * 1u))))) + 31)))) >> 5)) + ((u32)(7)))))) >> 3)))));
        pp_st_s32(((u32)((((u32)(((u32)(var_s4))) + (u32)((116)) * 1u)))), ((s32)pp_call_i(0x800A1E94u, "i", "func_800A1E94", 1, pp_ai((u32)(temp_v0_2)))));
        if ((pp_ld_s32(((u32)((((u32)(((u32)(sp7C))) + (u32)((140)) * 1u))))) == 0))
            {
                goto block_115;
            }
        (sp60 = (u32)(((u32)(((u32)(((u32)(var_s1_2))) + (u32)(150) * 1u)))));
        (sp64 = (u32)(((u32)(((u32)(((u32)(var_s1_2))) + (u32)(154) * 1u)))));
        (sp84 = (u32)(pp_ld_u32(0x801460E8u)));
        ((s32)pp_call_i(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x801460E0u)), pp_ai((u32)(pp_ld_u32(0x801460E8u)))));
        (temp_s0_2 = (u32)(pp_ld_u32(sp84)));
        pp_st_s32(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((8)) * 1u)))), 0);
        pp_st_s32(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((12)) * 1u)))), 0);
        pp_st_s8(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((16)) * 1u)))), var_s8);
        pp_st_s8(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((17)) * 1u)))), ((s8)(sp1A8)));
        (temp_t9_2 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_s1_2))) + (u32)((140)) * 1u)))))));
        pp_st_u32(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((68)) * 1u)))), ((u32)(((((u32)(((temp_t9_2 + 255)))) >> 8)))));
        pp_st_s32(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((64)) * 1u)))), temp_t9_2);
        (sp128 = (u32)(sp84));
        ((s32)pp_call_i(0x800A1644u, "iii", "func_800A1644", 3, pp_ai((u32)(((u32)(((u32)(temp_s0_2))) + (u32)(18) * 1u))), pp_ai((u32)(sp64)), pp_ai((u32)(16))));
        ((s32)pp_call_i(0x800A1644u, "iii", "func_800A1644", 3, pp_ai((u32)(((u32)(((u32)(temp_s0_2))) + (u32)(53) * 1u))), pp_ai((u32)(sp60)), pp_ai((u32)(4))));
        if ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((53)) * 1u))))))) == 0))
            {
                goto block_114;
            }
        pp_st_s8(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((54)) * 1u)))), ((s8)(0)));
block_114:
        pp_st_s32(((u32)((((u32)(((u32)(temp_s0_2))) + (u32)((72)) * 1u)))), 0);
        ((s32)pp_call_i(0x800A2D0Cu, "ii", "no_catchup", 2, pp_ai((u32)(0)), pp_ai((u32)(sp128))));   /* ROM: a1 = t0 = sp+0x128; a0 not read */
block_115:
        (temp_t6 = (s32)((sp1A8 + 1)));
        (sp7C += (u32)(40) * 1u);
        (sp78 = (s32)((s32)sp78 + (s32)(40)));
        (sp1A8 = (s32)(temp_t6));
        (var_s1_2 = (u32)(((u32)(((u32)(((u32)(var_s1_2))) + (u32)(40) * 1u)))));
        if ((temp_t6 != 16))
            {
                goto loop_109;
            }
block_116:
        (var_s8 = (s8)((s32)var_s8 + (s32)(1)));
        if ((((s32)(var_s8)) < 4))
            {
                goto loop_4;
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
        pp_st_s8(0x80144030u, pp_ld_s8(((_fp + 0) + (u32)(0) * 1u)));
        pp_st_s8(0x80144334u, pp_ld_s8(((_fp + 0) + (u32)(1) * 1u)));
        pp_st_s8(0x80144638u, pp_ld_s8(((_fp + 0) + (u32)(2) * 1u)));
        pp_st_s8(0x8014493Cu, pp_ld_s8(((_fp + 0) + (u32)(3) * 1u)));
block_118:
        return;
    }
}

PPRet pp_thunk_track_render_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_render_process((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_render_process = { "track_render_process", 0x800A377Cu, "ii", 'v', 32, pp_thunk_track_render_process, 'o' };
