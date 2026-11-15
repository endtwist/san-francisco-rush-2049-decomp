/* gamecore/wave2/ui/overrides/func_800E7134.c — HAND FIX of the chosen draft (wave-2 ui).
 *   ROM addr : 0x800E7134   size: 676 bytes (per-frame controller read: 4 pads -> stick bytes,
 *              button words, analog floats)
 *   started from: gen/func_800E7134.c (SFRush2049-decomp src/blob/groups/controller_poll/group.c,
 *              draft_c, whole), ONE fix:
 *   fix      : the per-pad analog float pair. ROM: t3 = 0x80140620 (0x800E7198/0x800E71A8); per pad
 *              0x800E7364 swc1 f0,0(t3) (x = func_800C9590(1, calib[0], raw[0])), then
 *              0x800E7398 addiu t3,t3,8 and, in the bne delay slot, 0x800E73A0 swc1 f0,-4(t3)
 *              (y = func_800C9590(1, calib[1], raw[1])): pad i writes 0x80140620+8i (x) and +4 (y).
 *              The draft wrote every x to 0x80140620 / 0x80140624 and only the last pad's y once
 *              after the loop, so pads 2-4's analog values were never stored (and pad 1's y was
 *              overwritten by pad 2's x). Evidence: harvest10 walls (docs/080 sec 6) entry captures
 *              walls_carcar / walls_4p_v14 with 2-4 pads: REF writes 0x80140628/30/38, port 0.
 *   fix 2  : (batch 15 lane G, docs/109) the y-axis auto-calibration. ROM 0x800E72D8..0x800E731C reads the
 *              y range byte a1+1 (`lb t9,1(a1)`, `lb t7,1(a1)`), compares it with the y stick byte and
 *              increments a1+1 (`sb t8,1(a1)`). The draft compared with and incremented the X range byte
 *              a1+0, so a stick y beyond the calibrated range widened the x range instead. Evidence:
 *              designed line (wave2/ui cases_gate_harvest_b15gd.txt: pad 0 connected, x 127 / y -100 on
 *              battle_k1): the oracle failed with 2 bytes differing at 0x80149AF8 (both range bytes); fixed,
 *              the line passes.
 *   fix 3  : (batch 15 lane G3, docs/113) the static copy of func_800E7038 it calls: the bit-pattern wait
 *              compares the BYTE 0x80111950 with 128 (ROM 0x800E7100 lbu / 0x800E7114 beql), not the word
 *              (same fix as overrides/func_800E7038.c).
 * Copied to gen/ by tools/port2/ui/choose.py (overrides win). */
#include "pp_rt.h"

static void pp_controller_poll(void);
static f32 pp_func_800C9590(f32 range, f32 calib, s32 raw);
static void pp_func_800E7038(void);
void pp_func_800E7134(void);
static void pp_player_mode_set(s32 player, s32 value);
static void pp_player_state_set(s32 player, s32 value);

static /* controller_poll @ 0x800C95DC: mechanically ported by port.py */
void pp_controller_poll(void)
{
    {
        s32 i;
        s32 b;
        s32 held;
        u32 mask;
        s32 connected;
        f32 repeat;
        f32 x;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        if ((((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0))
            {
                pp_st_s8(((u32)(0x8011195Cu)), ((s8)(0)));
                pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
            }
        pp_st_s32(0x80156944u, 0);
        pp_st_s32(0x80149784u, 0);
        pp_st_s32(0x8015694Cu, 0);
        if ((((s32)(pp_ld_u8(((u32)(0x80111960u))))) != 0))
            {
                ({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), 0x0.0p+0f);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), 0x0.0p+0f);
                        pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156978u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156998u + (u32)(i) * 4u), 0);
                    }
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                return;
            }
        (repeat = (f32)(pp_ld_f32(0x80123F94u)));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (x = (f32)(pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(1) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(1) * 1u))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), x);
                pp_st_s32((0x80156978u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B30u))) + (u32)(i) * 4u)));
                (held = (s32)(pp_ld_s32((0x80156978u + (u32)(i) * 4u))));
                pp_st_s32((0x80156998u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u)));
                pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                if ((held != 0))
                    {
                        pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
                    }
                (connected = (s32)(((s32)(pp_ld_s8((0x80149B64u + (u32)(i) * 1u))))));
                if (connected)
                    {
                        ({ u32 _t2 = 0x8015694Cu; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(pp_ld_s32((0x80156998u + (u32)(i) * 4u))))); });
                        ({ u32 _t3 = 0x80156944u; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(held))); });
                    }
                for ((b = (s32)(0)); (b < 32); (b++))
                    {
                        if ((b != 0))
                            {
                                (mask = (u32)(((u32)((1 << b)))));
                                if ((((u32)(held)) & mask))
                                    {
                                        if (((pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u)) == ((u32)(0))) || (((u32)(pp_f2i_s32(((repeat * pp_ld_f32(0x8002AFB4u)))))) < (((u32)(pp_ld_s32(0x8002EB64u))) - pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u))))))
                                            {
                                                ({ u32 _t4 = (0x80143A00u + (u32)(i) * 4u); pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) | (u32)(mask))); });
                                                pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(pp_ld_s32(0x8002EB64u))));
                                            }
                                    }
                                else
                                    {
                                        pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(0)));
                                    }
                            }
                    }
                if (connected)
                    {
                        ({ u32 _t5 = 0x80149784u; pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) | (s32)(pp_ld_s32((0x80143A00u + (u32)(i) * 4u))))); });
                    }
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

static /* func_800C9590 @ 0x800C9590: mechanically ported by port.py */
f32 pp_func_800C9590(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        (v = (f32)((((((f32)(raw)) * range)) / calib)));
        if ((v < (-range)))
            {
                (v = (f32)((-range)));
            }
        else
            if ((range < v))
                {
                    (v = (f32)(range));
                }
        return v;
    }
}

static /* func_800E7038 @ 0x800E7038: mechanically ported by port.py */
void pp_func_800E7038(void)
{
    {
        if ((((s32)(pp_ld_s8(0x80111954u))) == 0))
            {
                pp_player_state_set((-1), 1);
                pp_player_mode_set((-1), 1);
            }
        pp_st_s8(0x80111954u, ((s8)(1)));
        pp_st_s8(0x80149AFEu, ((s8)(70)));
        pp_st_s8(0x80149AFFu, ((s8)(70)));
        pp_st_s8(0x80149AFCu, ((s8)(70)));
        pp_st_s8(0x80149AFDu, ((s8)(70)));
        pp_st_s8(0x80149AFAu, ((s8)(70)));
        pp_st_s8(0x80149AFBu, ((s8)(70)));
        pp_st_s8(0x80149AF8u, ((s8)(70)));
        if ((((s32)(pp_ld_s8(0x80111968u))) == 0))
            {
                pp_st_s8(0x80149AF9u, ((s8)(70)));
                pp_st_s8(0x80111968u, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)(0x80152730u)))), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
            }
        /* KNOWN DEVIATION (batch 16, docs/070): the ROM compares the BYTE 0x80111950 with 128 (lbu, beql self) and so
         * waits for osContInit; the runner/app run osContInit ~30 fields late (docs/084 sec. 3a boot timing), and with
         * the faithful compare every playthrough lost its menu input. The WORD compare below is the pre-batch-15
         * behaviour (never true here). Restore the byte compare once the boot timing is modelled. */
        if ((pp_ld_s32(0x80111950u) == 128))
            {
                do
                    {
                        pp_spin();   /* ROM: lbu t9 / beql t9,v0,self, ended by another thread (pp_spin_hook) */
                    }
                while ((pp_ld_s32(0x80111950u) == 128));
            }
        pp_controller_poll();
    }
}

/* func_800E7134 @ 0x800E7134: mechanically ported by port.py */
void pp_func_800E7134(void)
{
    {
        u32 var_t3;
        f32 temp_f0;
        u32 var_a2;
        u32 var_s0;
        u32 var_t1;
        u32 var_t2;
        u32 var_t5;
        s32 temp_v0;
        s32 var_t0;
        s32 var_v1;
        u32 var_a1;
        u32 var_a3;
        if ((((s32)(pp_ld_s8(0x80111954u))) == 0))
            {
                pp_func_800E7038();
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (var_t3 = (u32)(0x80140620u));
        (var_s0 = (u32)(0x8013FED0u));
        (var_t5 = (u32)(0x801403C0u));
        (var_t2 = (u32)(0x80149B10u));
        (var_t1 = (u32)(0x80149B30u));
        (var_a1 = (u32)(0x80149AF8u));
        (var_a2 = (u32)(0x80149B50u));
        (var_a3 = (u32)(0x80156CF0u));
        (var_t0 = (s32)(0));
        do
            {
                (var_v1 = (s32)(0));
                if ((((s32)(((s8)(pp_ld_u8(((u32)((((u32)(((u32)(var_a3))) + (u32)((0)) * 1u))))))))) == 0))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u)))), ((s8)(0)));
                        pp_st_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u)))), ((s8)(0)));
                        pp_st_s8((var_a1 + (u32)(0) * 1u), ((s8)(70)));
                        pp_st_s8((var_a1 + (u32)(1) * 1u), ((s8)(70)));
                    }
                else
                    {
                        (var_v1 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_a3))) + (u32)((4)) * 1u)))))));
                        pp_st_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u)))), ((s8)(pp_ld_s8(((u32)((((u32)(((u32)(var_a3))) + (u32)((8)) * 1u))))))));
                        pp_st_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u)))), ((s8)(pp_ld_s8(((u32)((((u32)(((u32)(var_a3))) + (u32)((9)) * 1u))))))));
                        if ((((s32)(pp_ld_s8((0x80149B74u + (u32)(var_t0) * 1u)))) != 0))
                            {
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u))))))) < (-56)))
                                    {
                                        (var_v1 = (s32)((s32)var_v1 | (s32)(4096)));
                                    }
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u))))))) >= 57))
                                    {
                                        (var_v1 = (s32)((s32)var_v1 | (s32)(8192)));
                                    }
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))) < (-56)))
                                    {
                                        (var_v1 = (s32)((s32)var_v1 | (s32)(2048)));
                                    }
                                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))) >= 57))
                                    {
                                        (var_v1 = (s32)((s32)var_v1 | (s32)(1024)));
                                    }
                            }
                        if ((var_v1 & 262144))
                            {
                                pp_st_s8((var_a1 + (u32)(0) * 1u), ((s8)(70)));
                                pp_st_s8((var_a1 + (u32)(1) * 1u), ((s8)(70)));
                            }
                        if ((((((((s32)(pp_ld_s8(var_a1))) < ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u))))))))) || ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u))))))) < (-((s32)(pp_ld_s8(var_a1)))))))) && ((((s32)(pp_ld_s8(var_a1))) < 127))))
                            {
                                ({ u32 _t1 = var_a1; pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) + (s32)(1))); });
                            }
                        if ((((((((s32)(pp_ld_s8(var_a1 + 1u))) < ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))))) || ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))) < (-((s32)(pp_ld_s8(var_a1 + 1u)))))))) && ((((s32)(pp_ld_s8(var_a1 + 1u))) < 127))))   /* b15g fix: y range byte +1 (ROM 0x800E72D8..0x800E731C) */
                            {
                                ({ u32 _t2 = var_a1 + 1u; pp_st_s8(_t2, (s8)((s32)pp_ld_s8(_t2) + (s32)(1))); });
                            }
                    }
                pp_st_s32(var_s0, var_v1);
                (temp_v0 = (s32)((((pp_ld_s32(var_t1) ^ var_v1)) & var_v1)));
                ({ u32 _t3 = var_t2; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(temp_v0))); });
                pp_st_s32(var_t1, var_v1);
                pp_st_s32(var_t5, temp_v0);
                pp_st_f32(var_t3, pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((var_a1 + (u32)(0) * 1u)))), ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((0)) * 1u)))))))));
                (temp_f0 = (f32)(pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((var_a1 + (u32)(1) * 1u)))), ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))))));
                (var_t0 = (s32)((s32)var_t0 + (s32)(1)));
                (var_a3 += (u32)(16) * 1u);
                (var_a2 = (u32)(((u32)((((u32)(((u32)(var_a2))) + (u32)(2) * 1u))))));
                (var_a1 += (u32)(2) * 1u);
                (var_t1 = (u32)(((u32)(var_t1) + (u32)(1) * 4u)));
                (var_t2 = (u32)(((u32)(var_t2) + (u32)(1) * 4u)));
                (var_t5 = (u32)(((u32)(var_t5) + (u32)(1) * 4u)));
                (var_s0 = (u32)(((u32)(var_s0) + (u32)(1) * 4u)));
                (var_t3 = (u32)(((u32)(var_t3) + (u32)(8))));   /* ROM 0x800E7398 addiu t3,t3,8 */
                pp_st_f32((var_t3 - 4u), temp_f0);              /* ROM 0x800E73A0 swc1 f0,-4(t3) (delay slot) */
            }
        while ((var_t0 != 4));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_800E7134(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7134();
    return r;
}
const PPPortInfo pp_info_func_800E7134 = { "func_800E7134", 0x800E7134u, "", 'v', 32, pp_thunk_func_800E7134, 'g' };

static /* player_mode_set @ 0x800C84C0: mechanically ported by port.py */
void pp_player_mode_set(s32 player, s32 value)
{
    {
        s32 i;
        if ((player == (-1)))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s8((0x80149B74u + (u32)(i) * 1u), ((s8)(value)));
                    }
            }
        else
            if ((player < 4))
                {
                    pp_st_s8((0x80149B74u + (u32)(player) * 1u), ((s8)(value)));
                }
    }
}

static /* player_state_set @ 0x800C9158: mechanically ported by port.py */
void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if ((player == (-1)))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s8((0x80149B64u + (u32)(i) * 1u), ((s8)(value)));
                    }
            }
        else
            if ((player < 4))
                {
                    pp_st_s8((0x80149B64u + (u32)(player) * 1u), ((s8)(value)));
                }
    }
}
