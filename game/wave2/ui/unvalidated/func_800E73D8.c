/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800E73D8
 *   ROM addr : 0x800E73D8   size: 596 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/controller_poll/group.c : func_800E73D8 (attempt, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_controller_poll(void);
static f32 pp_func_800C9590(f32 range, f32 calib, s32 raw);
static void pp_func_800E7038(void);
static void pp_func_800E7134(void);
static void pp_player_mode_set(s32 player, s32 value);
static void pp_player_state_set(s32 player, s32 value);
s32 pp_func_800E73D8(void);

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
        if ((pp_ld_s32(0x80111950u) == 128))
            {
                do
                    {
                    }
                while ((pp_ld_s32(0x80111950u) == 128));
            }
        pp_controller_poll();
    }
}

static /* func_800E7134 @ 0x800E7134: mechanically ported by port.py */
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
                        if ((((((((s32)(pp_ld_s8(var_a1))) < ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))))) || ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(var_a2))) + (u32)((1)) * 1u))))))) < (-((s32)(pp_ld_s8(var_a1)))))))) && ((((s32)(pp_ld_s8(var_a1))) < 127))))
                            {
                                ({ u32 _t2 = var_a1; pp_st_s8(_t2, (s8)((s32)pp_ld_s8(_t2) + (s32)(1))); });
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
                (var_t3 = (u32)(0x80140624u));
            }
        while ((var_t0 != 4));
        pp_st_f32(0x80140624u, temp_f0);
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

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

/* func_800E73D8 @ 0x800E73D8: mechanically ported by port.py */
s32 pp_func_800E73D8(void)
{
    PP_FRAME(_fp, 48);
    {
        u32 rec;
        u32 pad;
        u32 st;
        s32 i;
        s32 b;
        s32 y;
        u16 buttons;
        u8 cnt;
        u32 end;
        pp_st_u32((_fp + 0), (((u32)(0))));
        if ((((s32)(pp_ld_s8(0x8011194Cu))) == 0))
            {
                pp_st_s8(0x8011194Cu, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)(((u32)(0x801527E4u)))), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)(((_fp + 36) + (u32)(0) * 4u))), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035458u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0))));
        (cnt = (u8)(((u8)((((s32)(pp_ld_u8(0x80111964u))) + 1)))));
        pp_st_u8(0x80111964u, cnt);
        if ((((s32)(cnt)) == 30))
            {
                pp_st_u8(0x80111964u, ((u8)(0)));
                ((s32)pp_call_i(0x80009730u, "i", "osContStartQuery", 1, pp_ai((u32)(((u32)(0x80035458u))))));
                do
                    {
                        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035458u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
                    }
                while ((((s32)(pp_ld_s16(((u32)(pp_ld_u32((_fp + 0))))))) != 5));
                pp_call_v(0x800097ACu, "i", "osContGetQuery", 1, pp_ai((u32)(((u32)(0x80149440u)))));
                pp_call_v(0x800A43FCu, "", "func_800A43FC", 0);
            }
        if ((((s32)pp_call_i(0x800097D0u, "i", "osContStartReadData2", 1, pp_ai((u32)(((u32)(0x80035458u)))))) != 0))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                return 0;
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80035458u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
        pp_call_v(0x80009854u, "i", "osContGetReadData", 1, pp_ai((u32)((_fp + 12))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        (st = (u32)(((u32)(0x80149440u))));
        (rec = (u32)(((u32)(0x80156CF0u))));
        (pad = (u32)((_fp + 12)));
        (end = (u32)(((u32)(((u32)(0x80156CF0u))) + (u32)(4) * 16u)));
        while ((rec != end))
            {
                if ((((((((s32)(pp_ld_u8((st + (u32)(3) * 1u)))) & 8)) != 0)) || ((((((s32)(pp_ld_u8((pad + 4 /*OSContPad.errno*/)))) & 8)) != 0))))
                    {
                        if ((((s32)(pp_ld_s8(((u32)(rec))))) != 0))
                            {
                                pp_st_s8(((u32)(rec)), ((s8)(0)));
                            }
                    }
                else
                    if ((((s32)(pp_ld_s8(((u32)(rec))))) == 0))
                        {
                            pp_st_s8(((u32)(rec)), ((s8)(1)));
                        }
                (st += (u32)(4) * 1u);
                if ((((s32)(pp_ld_s8(((u32)(rec))))) == 0))
                    {
                        pp_st_s8((pad + 3 /*OSContPad.stick_y*/), ((s8)(0)));
                        pp_st_s8((pad + 2 /*OSContPad.stick_x*/), pp_ld_s8((pad + 3 /*OSContPad.stick_y*/)));
                        pp_st_u16((pad + 0 /*OSContPad.button*/), ((u16)(0)));
                    }
                pp_st_u32((rec + 4 /*PadRec.mask*/), ((u32)(0)));
                (y = (s32)(((s32)(pp_ld_s8((pad + 3 /*OSContPad.stick_y*/))))));
                (buttons = (u16)(pp_ld_u16((pad + 0 /*OSContPad.button*/))));
                for ((b = (s32)(0)); (b < 19); (b++))
                    {
                        if ((((pp_ld_s32(((0x8011FAD4u) + (u32)(b) * 4u)) & ((s32)(buttons)))) != 0))
                            {
                                ({ u32 _t1 = (rec + 4 /*PadRec.mask*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)((1 << b)))))); });
                            }
                    }
                pp_st_s8((rec + 8 /*PadRec.x*/), pp_ld_s8((pad + 2 /*OSContPad.stick_x*/)));
                pp_st_s8((rec + 9 /*PadRec.y*/), ((s8)(y)));
                pp_st_u8(((rec + 10 /*PadRec.pad*/) + (u32)(0) * 1u), ((u8)(0)));
                pp_st_u8(((rec + 10 /*PadRec.pad*/) + (u32)(1) * 1u), ((u8)(0)));
                pp_st_u8(((rec + 10 /*PadRec.pad*/) + (u32)(2) * 1u), ((u8)(0)));
                pp_st_u8(((rec + 10 /*PadRec.pad*/) + (u32)(3) * 1u), ((u8)(0)));
                ({ u32 _o = rec; rec += 16u; _o; });
                ({ u32 _o = pad; pad += 6u; _o; });
            }
        pp_func_800E7134();
        return 1;
    }
}

PPRet pp_thunk_func_800E73D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800E73D8();
    return r;
}
const PPPortInfo pp_info_func_800E73D8 = { "func_800E73D8", 0x800E73D8u, "", 'i', 32, pp_thunk_func_800E73D8, 'g' };
