/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800EB90C
 *   ROM addr : 0x800EB90C   size: 2000 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/game_C97/func_800EB90C.c:func_800EB90C (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800EB90C.c. */
#include "pp_rt.h"

void pp_func_800EB90C(void);

/* func_800EB90C @ 0x800EB90C: mechanically ported by port.py */
void pp_func_800EB90C(void)
{
    {
        s32 selected;
        s32 index;
        s16 car;
        u32 player;
        u32 vehicle;
        u32 input;
        u32 camera;
        u32 object;
        s32 mode;
        s32 selection;
        u32 last_time;
        u32 delay;
        u32 random_value;
        u32 random_next;
        u32 choice;
        u32 contacts;
        u32 average;
        s32 contact_count;
        s32 model;
        if ((((pp_ld_s32(0x8014A110u) == 2) && ((pp_ld_u32(0x8015697Cu) & ((u32)(2))))) && ((pp_ld_u32(0x8015699Cu) & ((u32)(4))))))
            {
                (selected = (s32)(((s32)(pp_ld_u8(0x80150C04u)))));
                (player = (u32)((0x80152818u + (u32)(selected) * 952u)));
                pp_st_s8((player + 860 /*C97Player.selection*/), ((s8)((-1))));
                for (; ; )
                    {
                        (selected++);
                        ({ u32 _o = player; player += 952u; _o; });
                        if ((selected >= ((s32)(pp_ld_s16(0x801543CAu)))))
                            {
                                (player = (u32)(0x80152818u));
                                (selected = (s32)(0));
                            }
                        if (pp_ld_s16(((0x8014A250u + (u32)(selected) * 2056u) + 1992 /*C97Vehicle.active*/)))
                            break;
                        if ((((s32)(pp_ld_s8((player + 860 /*C97Player.selection*/)))) >= 0))
                            break;
                    }
                pp_st_s8((player + 860 /*C97Player.selection*/), ((s8)(0)));
                pp_st_u8(0x80150C04u, ((u8)(selected)));
            }
        (input = (u32)(0x8014A118u));
        (camera = (u32)(0x80150B70u));
        for ((index = (s32)(0)); (index < ((s32)(pp_ld_s16(0x80151AD0u)))); ((index++), ({ u32 _o = camera; camera += 152u; _o; })))
            {
                (selected = (s32)(((s32)(pp_ld_u8((camera + 148 /*C97Camera.player*/))))));
                (player = (u32)((0x80152818u + (u32)(selected) * 952u)));
                (vehicle = (u32)((0x8014A250u + (u32)(selected) * 2056u)));
                (mode = (s32)(((s32)(pp_ld_s8((player + 861 /*C97Player.mode*/))))));
                (selection = (s32)(((s32)(pp_ld_s8((player + 860 /*C97Player.selection*/))))));
                if ((pp_ld_s32(0x801174B4u) & 8))
                    {
                        (last_time = (u32)((0x801106A4u + (u32)(selection) * 4u)));
                        (delay = (u32)((0x801106B4u + (u32)(selection) * 4u)));
                        if (((((pp_ld_f32(delay) < (pp_ld_f32(0x801543CCu) - pp_ld_f32(last_time))) || (pp_ld_f32(0x801543CCu) < pp_ld_f32(last_time)))) && (mode != 4)))
                            {
                                if ((pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0) > 0x1.8000000000000p+1f))
                                    {
                                        pp_st_f32(last_time, pp_ld_f32(0x801543CCu));
                                        (random_value = (u32)(((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345)))));
                                        pp_st_u32(0x8011735Cu, random_value);
                                        (random_next = (u32)(((random_value * ((u32)(1103515245))) + ((u32)(12345)))));
                                        pp_st_u32(0x8011735Cu, random_next);
                                        pp_st_f32(delay, ((f32)(((((f64)((((((f32)(((((((s32)(random_value)) >> 16)) & 32767)))) * 0x1.0000000000000p+0f) / 0x1.0000000000000p+15f)))) + 0x1.4000000000000p+1)))));
                                        (choice = (u32)(pp_f2i_u32((((((f32)(((((((s32)(random_next)) >> 16)) & 32767)))) * 0x1.6000000000000p+3f) / 0x1.0000000000000p+15f)))));
                                        switch (choice)
                                            {
                                                case ((u32)(0)):
                                                    (mode = (s32)(0));
                                                break;
                                                case ((u32)(1)):
                                                    (mode = (s32)(1));
                                                pp_st_f32(((0x801526A8u + (u32)(selection) * 12u) + (u32)(0) * 4u), 0x0.0p+0f);
                                                pp_st_f32(((0x801526A8u + (u32)(selection) * 12u) + (u32)(1) * 4u), 0x0.0p+0f);
                                                pp_st_f32(((0x801526A8u + (u32)(selection) * 12u) + (u32)(2) * 4u), 0x0.0p+0f);
                                                break;
                                                case ((u32)(2)):
                                                    if ((mode != 3))
                                                        (mode = (s32)(2));
                                                break;
                                                case ((u32)(3)):
                                                    if ((mode != 2))
                                                        (mode = (s32)(3));
                                                break;
                                                case ((u32)(4)):
                                                    pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai((u32)(player)));
                                                (mode = (s32)(10));
                                                break;
                                                default:
                                                    (mode = (s32)(6));
                                                pp_call_v(0x800EB690u, "i", "world_object_destroy", 1, pp_ai((u32)(player)));
                                                pp_st_f32(delay, 0x1.8000000000000p+1f);
                                                break;
                                            }
                                    }
                            }
                    }
                else
                    if ((((s32)(pp_ld_s8((0x80110680u + (u32)(pp_ld_u8((input + 0 /*C97Input.controller*/))) * 1u)))) && (mode != 4)))
                        (mode = (s32)(5));
                    else
                        if (((mode != 4) && ((pp_ld_u32((input + 52 /*C97Input.pressed*/)) & pp_ld_u32((input + 4 /*C97Input.buttons*/))))))
                            {
                                (mode++);
                                if ((mode >= 4))
                                    (mode = (s32)(0));
                                if (pp_ld_s32((pp_ld_u32(pp_ld_u32((input + 72 /*C97Input.handle*/))) + 44 /*C97File.state*/)))
                                    pp_call_v(0x800CC8C8u, "ii", "func_800CC8C8", 2, pp_ai((u32)(pp_ld_u32((input + 72 /*C97Input.handle*/)))), pp_ai((u32)(((u8)(mode)))));
                                if ((mode == 1))
                                    {
                                        pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 12u) + (u32)(0) * 4u), 0x0.0p+0f);
                                        pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 12u) + (u32)(1) * 4u), 0x0.0p+0f);
                                        pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 12u) + (u32)(2) * 4u), 0x0.0p+0f);
                                    }
                                else
                                    if ((mode == 2))
                                        {
                                            pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai((u32)(player)));
                                            pp_st_f32((((0x80150B70u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 152u) + 132 /*C97Camera.position*/) + (u32)(0) * 4u), pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(0) * 4u)));
                                            pp_st_f32((((0x80150B70u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 152u) + 132 /*C97Camera.position*/) + (u32)(1) * 4u), (pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(1) * 4u)) + 0x1.0000000000000p+0f));
                                            pp_st_f32((((0x80150B70u + (u32)(pp_ld_s8((player + 860 /*C97Player.selection*/))) * 152u) + 132 /*C97Camera.position*/) + (u32)(2) * 4u), pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(2) * 4u)));
                                        }
                                    else
                                        if ((mode == 3))
                                            pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai((u32)(player)));
                            }
                if ((mode != ((s32)(pp_ld_s8((player + 861 /*C97Player.mode*/))))))
                    {
                        pp_st_s8((player + 862 /*C97Player.next_mode*/), ((s8)(mode)));
                        pp_st_s8((player + 861 /*C97Player.mode*/), ((s8)(mode)));
                    }
                pp_call_v(0x800EB028u, "i", "func_800EB028", 1, pp_ai((u32)(player)));
                (contacts = (u32)((0x801525F8u + (u32)(selection) * 1u)));
                (average = (u32)((0x80152680u + (u32)(selection) * 4u)));
                pp_st_s8(contacts, ((s8)(0)));
                pp_st_f32(average, 0x0.0p+0f);
                ({ u32 _o = input; input += 76u; _o; });
                if ((pp_ld_f32(((vehicle + 1516 /*C97Vehicle.contact_height*/) + (u32)(0) * 4u)) < 0x1.0000000000000p+2f))
                    {
                        ({ u32 _t1 = contacts; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; });
                        ({ u32 _t2 = average; pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32(((vehicle + 1484 /*C97Vehicle.contact_value*/) + (u32)(0) * 4u))))); });
                    }
                if ((pp_ld_f32(((vehicle + 1516 /*C97Vehicle.contact_height*/) + (u32)(1) * 4u)) < 0x1.0000000000000p+2f))
                    {
                        ({ u32 _t3 = contacts; s8 _o = pp_ld_s8(_t3); s8 _n = (s8)(_o + 1); pp_st_s8(_t3, _n); _o; });
                        ({ u32 _t4 = average; pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(pp_ld_f32(((vehicle + 1484 /*C97Vehicle.contact_value*/) + (u32)(1) * 4u))))); });
                    }
                if ((pp_ld_f32(((vehicle + 1516 /*C97Vehicle.contact_height*/) + (u32)(2) * 4u)) < 0x1.0000000000000p+2f))
                    {
                        ({ u32 _t5 = contacts; s8 _o = pp_ld_s8(_t5); s8 _n = (s8)(_o + 1); pp_st_s8(_t5, _n); _o; });
                        ({ u32 _t6 = average; pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32(((vehicle + 1484 /*C97Vehicle.contact_value*/) + (u32)(2) * 4u))))); });
                    }
                if ((pp_ld_f32(((vehicle + 1516 /*C97Vehicle.contact_height*/) + (u32)(3) * 4u)) < 0x1.0000000000000p+2f))
                    {
                        ({ u32 _t7 = contacts; s8 _o = pp_ld_s8(_t7); s8 _n = (s8)(_o + 1); pp_st_s8(_t7, _n); _o; });
                        ({ u32 _t8 = average; pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) + (f32)(pp_ld_f32(((vehicle + 1484 /*C97Vehicle.contact_value*/) + (u32)(3) * 4u))))); });
                    }
                (contact_count = (s32)(((s32)(pp_ld_s8(contacts)))));
                if ((contact_count >= 3))
                    ({ u32 _t9 = average; pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) / (f32)(((f32)(contact_count))))); });
                else
                    pp_st_f32(average, 0x0.0p+0f);
            }
        pp_call_v(0x800CFCA8u, "", "func_800CFCA8", 0);
        for ((car = (s16)(((s16)(0)))); (((s32)(car)) < 6); (car++))
            {
                (vehicle = (u32)((0x8014A250u + (u32)(car) * 2056u)));
                if (pp_ld_s16((vehicle + 1992 /*C97Vehicle.active*/)))
                    {
                        (player = (u32)((0x80152818u + (u32)(car) * 952u)));
                        (model = (s32)(pp_ld_s32((player + 244 /*C97Player.model*/))));
                        if ((((model >= 0) && (((s32)(pp_ld_s8((vehicle + 1996 /*C97Vehicle.state*/)))) != 2)) && (!pp_ld_s8((vehicle + 2015 /*C97Vehicle.hidden*/)))))
                            {
                                (object = (u32)(pp_ld_u32(((0x8012E700u + (u32)(((s16)(model))) * 68u) + 8 /*C97Model.object*/))));
                                pp_st_f32(((object + 36 /*C97Object.position*/) + (u32)(0) * 4u), pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(0) * 4u)));
                                pp_st_f32(((object + 36 /*C97Object.position*/) + (u32)(1) * 4u), pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(1) * 4u)));
                                pp_st_f32(((object + 36 /*C97Object.position*/) + (u32)(2) * 4u), pp_ld_f32(((player + 8 /*C97Player.position*/) + (u32)(2) * 4u)));
                                ({ u32 _t10 = ((object + 36 /*C97Object.position*/) + (u32)(1) * 4u); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) + (f32)(0x1.0000000000000p-2f))); });
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((player + 80 /*C97Player.basis*/))), pp_ai((u32)(object)));
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800EB90C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EB90C();
    return r;
}
const PPPortInfo pp_info_func_800EB90C = { "func_800EB90C", 0x800EB90Cu, "", 'v', 32, pp_thunk_func_800EB90C, 'g' };
