/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : CheckCameraView
 *   ROM addr : 0x800EB90C   size: 2000 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/game_C97/CheckCameraView.c:CheckCameraView (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/camera/CheckCameraView.c. */
#include "pp_rt.h"

void pp_CheckCameraView(void);

/* CheckCameraView @ 0x800EB90C: mechanically ported by port.py */
void pp_CheckCameraView(void)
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
        if (pp_ld_s32(0x8014A110u) == 2 && (pp_ld_u32(0x8015697Cu) & 2) && (pp_ld_u32(0x8015699Cu) & 4))
            {
                selected = pp_ld_u8(0x80150C04u);
                player = 0x80152818u + (u32)selected * 952u;
                pp_st_s8(player + 860 /*C97Player.selection*/, -1);
                for (; ; )
                    {
                        selected++;
                        ({ u32 _o = player; player += 952u; _o; });
                        if (selected >= pp_ld_s16(0x801543CAu))
                            {
                                player = 0x80152818u;
                                selected = 0;
                            }
                        if (pp_ld_s16(0x8014A250u + (u32)selected * 2056u + 1992 /*C97Vehicle.active*/))
                            break;
                        if (pp_ld_s8(player + 860 /*C97Player.selection*/) >= 0)
                            break;
                    }
                pp_st_s8(player + 860 /*C97Player.selection*/, 0);
                pp_st_u8(0x80150C04u, (u8)selected);
            }
        input = 0x8014A118u;
        camera = 0x80150B70u;
        for (index = 0; index < pp_ld_s16(0x80151AD0u); index++, ({ u32 _o = camera; camera += 152u; _o; }))
            {
                selected = pp_ld_u8(camera + 148 /*C97Camera.player*/);
                player = 0x80152818u + (u32)selected * 952u;
                vehicle = 0x8014A250u + (u32)selected * 2056u;
                mode = pp_ld_s8(player + 861 /*C97Player.mode*/);
                selection = pp_ld_s8(player + 860 /*C97Player.selection*/);
                if (pp_ld_s32(0x801174B4u) & 8)
                    {
                        last_time = 0x801106A4u + (u32)selection * 4u;
                        delay = 0x801106B4u + (u32)selection * 4u;
                        if ((pp_ld_f32(delay) < pp_ld_f32(0x801543CCu) - pp_ld_f32(last_time) || pp_ld_f32(0x801543CCu) < pp_ld_f32(last_time)) && mode != 4)
                            {
                                if (pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0) > 3.0f)
                                    {
                                        pp_st_f32(last_time, pp_ld_f32(0x801543CCu));
                                        random_value = pp_ld_u32(0x8011735Cu) * 1103515245 + 12345;
                                        pp_st_u32(0x8011735Cu, random_value);
                                        random_next = random_value * 1103515245 + 12345;
                                        pp_st_u32(0x8011735Cu, random_next);
                                        pp_st_f32(delay, (f32)(((f32)(((s32)random_value >> 16) & 32767) * 1.0f) / 32768.0f + 2.5));
                                        choice = pp_f2i_u32(((f32)(((s32)random_next >> 16) & 32767) * 11.0f) / 32768.0f);
                                        switch (choice)
                                            {
                                                case ((u32)0):
                                                    mode = 0;
                                                break;
                                                case ((u32)1):
                                                    mode = 1;
                                                pp_st_f32(0x801526A8u + (u32)selection * 12u + 0 * 4u, 0.0f);
                                                pp_st_f32(0x801526A8u + (u32)selection * 12u + 1 * 4u, 0.0f);
                                                pp_st_f32(0x801526A8u + (u32)selection * 12u + 2 * 4u, 0.0f);
                                                break;
                                                case ((u32)2):
                                                    if (mode != 3)
                                                        mode = 2;
                                                break;
                                                case ((u32)3):
                                                    if (mode != 2)
                                                        mode = 3;
                                                break;
                                                case ((u32)4):
                                                    pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(player));
                                                mode = 10;
                                                break;
                                                default:
                                                    mode = 6;
                                                pp_call_v(0x800EB690u, "i", "init_camera_on_track", 1, pp_ai(player));
                                                pp_st_f32(delay, 3.0f);
                                                break;
                                            }
                                    }
                            }
                    }
                else
                    if (pp_ld_s8(0x80110680u + pp_ld_u8(input + 0 /*C97Input.controller*/) * 1u) && mode != 4)
                        mode = 5;
                    else
                        if (mode != 4 && (pp_ld_u32(input + 52 /*C97Input.pressed*/) & pp_ld_u32(input + 4 /*C97Input.buttons*/)))
                            {
                                mode++;
                                if (mode >= 4)
                                    mode = 0;
                                if (pp_ld_s32(pp_ld_u32(pp_ld_u32(input + 72 /*C97Input.handle*/)) + 44 /*C97File.state*/))
                                    pp_call_v(0x800CC8C8u, "ii", "profile_view_set", 2, pp_ai(pp_ld_u32(input + 72 /*C97Input.handle*/)), pp_ai((u8)mode));
                                if (mode == 1)
                                    {
                                        pp_st_f32(0x801526A8u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 12u + 0 * 4u, 0.0f);
                                        pp_st_f32(0x801526A8u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 12u + 1 * 4u, 0.0f);
                                        pp_st_f32(0x801526A8u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 12u + 2 * 4u, 0.0f);
                                    }
                                else
                                    if (mode == 2)
                                        {
                                            pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(player));
                                            pp_st_f32(0x80150B70u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 152u + 132 /*C97Camera.position*/ + 0 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 0 * 4u));
                                            pp_st_f32(0x80150B70u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 152u + 132 /*C97Camera.position*/ + 1 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 1 * 4u) + 1.0f);
                                            pp_st_f32(0x80150B70u + (u32)pp_ld_s8(player + 860 /*C97Player.selection*/) * 152u + 132 /*C97Camera.position*/ + 2 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 2 * 4u));
                                        }
                                    else
                                        if (mode == 3)
                                            pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(player));
                            }
                if (mode != pp_ld_s8(player + 861 /*C97Player.mode*/))
                    {
                        pp_st_s8(player + 862 /*C97Player.next_mode*/, (s8)mode);
                        pp_st_s8(player + 861 /*C97Player.mode*/, (s8)mode);
                    }
                pp_call_v(0x800EB028u, "i", "setcamview", 1, pp_ai(player));
                contacts = 0x801525F8u + (u32)selection * 1u;
                average = 0x80152680u + (u32)selection * 4u;
                pp_st_s8(contacts, 0);
                pp_st_f32(average, 0.0f);
                ({ u32 _o = input; input += 76u; _o; });
                if (pp_ld_f32(vehicle + 1516 /*C97Vehicle.contact_height*/ + 0 * 4u) < 4.0f)
                    {
                        pp_st_s8(contacts, (s8)(pp_ld_s8(contacts) + 1));
                        pp_st_f32(average, pp_ld_f32(average) + pp_ld_f32(vehicle + 1484 /*C97Vehicle.contact_value*/ + 0 * 4u));
                    }
                if (pp_ld_f32(vehicle + 1516 /*C97Vehicle.contact_height*/ + 1 * 4u) < 4.0f)
                    {
                        pp_st_s8(contacts, (s8)(pp_ld_s8(contacts) + 1));
                        pp_st_f32(average, pp_ld_f32(average) + pp_ld_f32(vehicle + 1484 /*C97Vehicle.contact_value*/ + 1 * 4u));
                    }
                if (pp_ld_f32(vehicle + 1516 /*C97Vehicle.contact_height*/ + 2 * 4u) < 4.0f)
                    {
                        pp_st_s8(contacts, (s8)(pp_ld_s8(contacts) + 1));
                        pp_st_f32(average, pp_ld_f32(average) + pp_ld_f32(vehicle + 1484 /*C97Vehicle.contact_value*/ + 2 * 4u));
                    }
                if (pp_ld_f32(vehicle + 1516 /*C97Vehicle.contact_height*/ + 3 * 4u) < 4.0f)
                    {
                        pp_st_s8(contacts, (s8)(pp_ld_s8(contacts) + 1));
                        pp_st_f32(average, pp_ld_f32(average) + pp_ld_f32(vehicle + 1484 /*C97Vehicle.contact_value*/ + 3 * 4u));
                    }
                contact_count = pp_ld_s8(contacts);
                if (contact_count >= 3)
                    pp_st_f32(average, pp_ld_f32(average) / (f32)contact_count);
                else
                    pp_st_f32(average, 0.0f);
            }
        pp_call_v(0x800CFCA8u, "", "blink_resurrecting_cars", 0);
        for (car = 0; car < 6; car++)
            {
                vehicle = 0x8014A250u + (u32)car * 2056u;
                if (pp_ld_s16(vehicle + 1992 /*C97Vehicle.active*/))
                    {
                        player = 0x80152818u + (u32)car * 952u;
                        model = pp_ld_s32(player + 244 /*C97Player.model*/);
                        if (model >= 0 && pp_ld_s8(vehicle + 1996 /*C97Vehicle.state*/) != 2 && !pp_ld_s8(vehicle + 2015 /*C97Vehicle.hidden*/))
                            {
                                object = pp_ld_u32(0x8012E700u + (u32)(s16)model * 68u + 8 /*C97Model.object*/);
                                pp_st_f32(object + 36 /*C97Object.position*/ + 0 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 0 * 4u));
                                pp_st_f32(object + 36 /*C97Object.position*/ + 1 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 1 * 4u));
                                pp_st_f32(object + 36 /*C97Object.position*/ + 2 * 4u, pp_ld_f32(player + 8 /*C97Player.position*/ + 2 * 4u));
                                pp_st_f32(object + 36 /*C97Object.position*/ + 1 * 4u, pp_ld_f32(object + 36 /*C97Object.position*/ + 1 * 4u) + 0.25f);
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(player + 80 /*C97Player.basis*/), pp_ai(object));
                            }
                    }
            }
    }
}

PPRet pp_thunk_CheckCameraView(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_CheckCameraView();
    return r;
}
const PPPortInfo pp_info_CheckCameraView = { "CheckCameraView", 0x800EB90Cu, "", 'v', 32, pp_thunk_CheckCameraView, 'g' };
