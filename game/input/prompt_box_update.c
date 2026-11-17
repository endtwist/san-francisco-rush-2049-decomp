/*
 * prompt_box_update — per-frame update of one player's prompt box.
 *
 * arg0 is the player; the boxes live at 0x80153FD8 + 88 * player, two 44-byte slots each. It finds the slot in use (claiming a
 * free one and setting the caller's flags when none is) and draws it according to its mode: a title with the player number,
 * the plain prompt text, controller-pak related messages and several timed messages (modes 10..14 wait on a deadline against
 * the retrace tick). Modes 5, 7 and 8 draw through prompt_box_title_two_options_draw, the text modes through prompt_box_title_draw. The
 * helpers toggle a slot's enable and mark it done.
 *
 * ROM: 0x800DD4AC (2552 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1);
static void pp_prompt_box_mark_done(s32 arg1, s32 arg2);
void pp_prompt_box_update(s32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4);

static
void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1)
{
    {
        s32 temp_s0;
        u32 temp_s1;
        temp_s1 = (u32)(arg0 * 88 + arg1 * 44) * 1u + 0x80153FD8u;
        temp_s0 = pp_ld_s32(temp_s1 + 32 * 1u);
        if (temp_s0 & 3072)
            {
                menu_input_sound_leftright(pp_ld_s32(temp_s1 + 32 * 1u));
                pp_st_s8(temp_s1 + 1 * 1u, (s8)!pp_ld_s8(temp_s1 + 1 * 1u));
            }
        if (pp_ld_s32(temp_s1 + 32 * 1u) & 2)
            {
                snd_play(37, 0, 1, 0u);
                pp_st_s8(temp_s1 + 0 * 1u, 1);
            }
    }
}

static
void pp_prompt_box_mark_done(s32 arg1, s32 arg2)
{
    {
        u32 p;
        s32 v;
        p = 0x80153FD8u + (u32)(arg1 * 88) * 1u + (u32)(arg2 * 44) * 1u;
        v = pp_ld_s32(p + 32 * 1u);
        if ((v & 7) != 0)
            {
                menu_input_sound_play(v);
                pp_st_u8(p, 1);
            }
    }
}

void pp_prompt_box_update(s32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4)
{
    PP_FRAME(_fp, 1768);
    {
        s32 sp764;
        s32 sp5C;
        u32 sp58;
        s16 temp_a2;
        s16 temp_s0;
        s16 temp_v1;
        s32 temp_a0;
        s32 temp_t8;
        s32 temp_t9;
        s32 var_a1;
        s32 var_s0;
        s32 var_s4;
        u32 temp_v1_2;
        u32 var_s1;
        u32 var_s1_2;
        u32 var_s1_3;
        if (arg4 != 0 && (s32)pp_call_i(arg4, "", "indirect", 0) != 0)
            {
                prompt_box_mode_clear(arg0);
            }
        temp_t8 = (s32)(0x80153FD8u + (u32)(arg0 * 88) * 1u);
        sp5C = temp_t8;
        var_s1 = (u32)(temp_t8 + 44);
        var_s4 = 1;
loop_4:
        if (pp_ld_s32(var_s1 + 20 * 1u) == 0)
            {
                if (pp_ld_s8(var_s1 + 0 * 1u) == 0)
                    {
                        pp_st_s8(var_s1 + 0 * 1u, 1);
                        pp_st_s8(arg3, 1);
                        pp_st_s8(arg2, 0);
                        pp_st_s8(arg1, 0);
                        goto block_58;
                    }
                var_s4 = var_s4 - 1;
                var_s1 = var_s1 - 44 * 1u;
                if (var_s4 < 0)
                    {
                        goto block_8;
                    }
                goto loop_4;
            }
block_8:
        if (var_s4 >= 0)
            {
                pp_st_s32(var_s1 + 32 * 1u, pp_ld_s32(2148886860u));
                pp_st_s32(var_s1 + 36 * 1u, pp_ld_s32(2148886852u));
                rom_osRecvMesg(2148819408u, 0, 1);
                sp58 = var_s1;
                text_font_set(11);
                rom_osSendMesg(2148819408u, 0, 0);
                text_color_set(1);
                rom_osRecvMesg(2148819408u, 0, 1);
                sp58 = var_s1;
                text_font_set(11);
                var_s1_2 = var_s1;
                rom_osSendMesg(2148819408u, 0, 0);
                text_color_set(1);
                rom_sprintf(_fp + 0, 2148667488u, arg0 + 1);
                temp_s0 = (s16)(pp_div_s32(pp_ld_s16(var_s1_2 + 28 * 1u), 2) + pp_ld_s16(var_s1_2 + 24 * 1u));
                text_draw((s16)((u32)temp_s0 - ((u32)text_width(_fp + 0, -1) >> 1)), (s32)pp_ld_s16(var_s1_2 + 26 * 1u), _fp + 0);
                temp_t9 = pp_ld_s32(var_s1_2 + 20 * 1u);
                switch (temp_t9)
                    {
                        case 1:
                            sp58 = var_s1_2;
                        pp_prompt_box_toggle_enable(arg0, var_s4);
                        rom_osRecvMesg(2148819408u, 0, 1);
                        sp58 = var_s1_2;
                        text_font_set(11);
                        rom_osSendMesg(2148819408u, 0, 0);
                        text_color_set(1);
                        text_strcpy(_fp + 76, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 404 * 1u));
                        text_strcat(_fp + 76, 2148667504u);
                        text_strcat(_fp + 76, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 408 * 1u));
                        temp_a2 = pp_ld_s16(var_s1_2 + 28 * 1u);
                        temp_v1 = (s16)(pp_ld_s16(var_s1_2 + 30 * 1u) - 20);
                        pp_st_s32(2148634144u + 0 * 1u, 1);
                        pp_st_s32(2148634144u + 4 * 1u, 1);
                        text_draw_wrapped((s16)(pp_div_s32(temp_a2, 2) + pp_ld_s16(var_s1_2 + 24 * 1u)), (s16)(pp_div_s32(temp_v1, 2) + pp_ld_s16(var_s1_2 + 26 * 1u) + 20), temp_a2, temp_v1, (s16)-1, 0, _fp + 76);
                        pp_st_s32(2148634144u + 4 * 1u, 3);
                        pp_st_s32(2148634144u + 0 * 1u, 0);
                        rom_osRecvMesg(2148819408u, 0, 1);
                        sp58 = var_s1_2;
                        text_font_set(11);
                        rom_osSendMesg(2148819408u, 0, 0);
                        break;
                        case 2:
                            if (!(pp_ld_s32(0x801174B4u) & 2080636926))
                                {
                                    sp58 = var_s1_2;
                                    pp_prompt_box_toggle_enable(arg0, var_s4);
                                }
                            else
                                {
                                    pp_prompt_box_mark_done(arg0, var_s4);
                                }
                        sp58 = var_s1_2;
                        sp764 = var_s4;
                        prompt_box_text_draw(arg0, var_s4);
                        break;
                        case 3:
                            sp58 = var_s1_2;
                        pp_prompt_box_toggle_enable(arg0, var_s4);
                        if (pp_ld_s8(var_s1_2 + 16 * 1u) == 0)
                            {
                                var_a1 = pp_ld_s32(pp_ld_u32(0x8017A4E4u) + 428 * 1u);
                            }
                        else
                            {
                                var_a1 = pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 424 * 1u);
                            }
                        text_strcpy(_fp + 372, var_a1);
                        text_strcat(_fp + 372, 2148667508u);
                        text_strcat(_fp + 372, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 432 * 1u));
                        sp764 = var_s4;
                        sp58 = var_s1_2;
                        pp_call_v(0x800DCDF4u, "iiiiii", "prompt_box_title_two_options_draw", 6, pp_ai((u32)pp_ld_s8(var_s1_2 + 1 * 1u)), pp_ai((u32)arg0), pp_ai((u32)var_s4), pp_ai(_fp + 372), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 50 * 1u) * 4u)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E4u) + 944 * 1u)));
                        break;
                        case 4:
                            pp_prompt_box_mark_done(arg0, var_s4);
                        text_strcpy(_fp + 700, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 436 * 1u));
                        text_strcat(_fp + 700, 2148667512u);
                        text_strcat(_fp + 700, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 440 * 1u));
                        sp58 = var_s1_2;
                        sp764 = var_s4;
                        prompt_box_title_draw(arg0, var_s4, _fp + 700);
                        break;
                        case 15:
                            pp_prompt_box_mark_done(arg0, var_s4);
                        text_strcpy(_fp + 972, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 444 * 1u));
                        text_strcat(_fp + 972, 2148667528u);
                        text_strcat(_fp + 972, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 408 * 1u));
                        sp58 = var_s1_2;
                        sp764 = var_s4;
                        prompt_box_title_draw(arg0, var_s4, _fp + 972);
                        break;
                        case 5:
                            case 7:
                                sp58 = var_s1_2;
                        pp_prompt_box_toggle_enable(arg0, var_s4);
                        sp764 = var_s4;
                        pp_call_v(0x800DCDF4u, "iiiiii", "prompt_box_title_two_options_draw", 6, pp_ai((u32)pp_ld_s8(var_s1_2 + 1 * 1u)), pp_ai((u32)arg0), pp_ai((u32)var_s4), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 444 * 1u)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 52 * 1u) + 1) * 4u)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E4u) + 944 * 1u)));
                        break;
                        case 8:
                            sp58 = var_s1_2;
                        pp_prompt_box_toggle_enable(arg0, var_s4);
                        sp764 = var_s4;
                        pp_call_v(0x800DCDF4u, "iiiiii", "prompt_box_title_two_options_draw", 6, pp_ai((u32)pp_ld_s8(var_s1_2 + 1 * 1u)), pp_ai((u32)arg0), pp_ai((u32)var_s4), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 448 * 1u)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 48 * 1u) + 0) * 4u)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 48 * 1u) + 1) * 4u)));
                        break;
                        case 6:
                            sp58 = var_s1_2;
                        pp_prompt_box_toggle_enable(arg0, var_s4);
                        text_strcpy(_fp + 1236, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 452 * 1u));
                        text_strcat(_fp + 1236, 2148667516u);
                        text_strcat(_fp + 1236, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 456 * 1u));
                        sp58 = var_s1_2;
                        sp764 = var_s4;
                        prompt_box_title_draw(arg0, var_s4, _fp + 1236);
                        break;
                        case 9:
                            pp_prompt_box_mark_done(arg0, var_s4);
                        text_strcpy(_fp + 1500, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 460 * 1u));
                        text_strcat(_fp + 1500, 2148667520u);
                        text_strcat(_fp + 1500, pp_ld_s32(pp_ld_u32(0x8017A4E4u + 0 * 1u) + 440 * 1u));
                        sp58 = var_s1_2;
                        sp764 = var_s4;
                        prompt_box_title_draw(arg0, var_s4, _fp + 1500);
                        break;
                        case 10:
                            temp_a0 = pp_ld_s32(var_s1_2 + 32 * 1u);
                        if (temp_a0 & 2048)
                            {
                                menu_input_sound_updown(temp_a0);
                                if (pp_ld_s8(var_s1_2 + 1 * 1u) != 0)
                                    {
                                        pp_st_s8(var_s1_2 + 1 * 1u, 0);
                                        pp_st_s8(var_s1_2 + 2 * 1u, 1);
                                    }
                                else
                                    if (pp_ld_s8(var_s1_2 + 2 * 1u) != 0)
                                        {
                                            pp_st_s8(var_s1_2 + 2 * 1u, 0);
                                        }
                                    else
                                        {
                                            pp_st_s8(var_s1_2 + 1 * 1u, 1);
                                        }
                            }
                        if (pp_ld_s32(var_s1_2 + 32 * 1u) & 1024)
                            {
                                menu_input_sound_updown(pp_ld_s32(var_s1_2 + 32 * 1u));
                                if (pp_ld_s8(var_s1_2 + 1 * 1u) != 0)
                                    {
                                        pp_st_s8(var_s1_2 + 1 * 1u, 0);
                                    }
                                else
                                    if (pp_ld_s8(var_s1_2 + 2 * 1u) != 0)
                                        {
                                            pp_st_s8(var_s1_2 + 2 * 1u, 0);
                                            pp_st_s8(var_s1_2 + 1 * 1u, 1);
                                        }
                                    else
                                        {
                                            pp_st_s8(var_s1_2 + 2 * 1u, 1);
                                        }
                            }
                        if (pp_ld_s32(var_s1_2 + 32 * 1u) & 2)
                            {
                                snd_play(37, 0, 1, 0);
                                pp_st_s8(var_s1_2 + 0 * 1u, 1);
                            }
                        temp_v1_2 = (u32)(pp_ld_s32(0x8017A4E0u + 16 * 1u) + pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 * 1u) + 52 * 1u) * 4);
                        sp764 = var_s4;
                        sp58 = var_s1_2;
                        prompt_box_title_three_options_draw(pp_ld_s8(var_s1_2 + 1 * 1u), arg0, var_s4, pp_ld_s8(var_s1_2 + 2 * 1u), pp_ld_s32(pp_ld_u32(0x8017A4E4u) + 472 * 1u), pp_ld_s32(pp_ld_u32(0x8017A4E4u) + 944 * 1u), pp_ld_s32(temp_v1_2 + 0 * 1u), pp_ld_s32(temp_v1_2 + 4 * 1u));
                        break;
                        case 11:
                            if (pp_ld_u32(var_s1_2 + 40 * 1u) < (u32)pp_ld_s32(0x8002EB64u))
                                {
                                    pp_st_s8(var_s1_2 + 0 * 1u, 1);
                                }
                        sp764 = var_s4;
                        sp58 = var_s1_2;
                        prompt_box_title_draw(arg0, var_s4, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 476 * 1u));
                        break;
                        case 12:
                            if (pp_ld_u32(var_s1_2 + 40 * 1u) < (u32)pp_ld_s32(0x8002EB64u))
                                {
                                    pp_st_s8(var_s1_2 + 0 * 1u, 1);
                                }
                        sp764 = var_s4;
                        sp58 = var_s1_2;
                        prompt_box_title_draw(arg0, var_s4, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 480 * 1u));
                        break;
                        case 13:
                            if (pp_ld_u32(var_s1_2 + 40 * 1u) < (u32)pp_ld_s32(0x8002EB64u))
                                {
                                    pp_st_s8(var_s1_2 + 0 * 1u, 1);
                                }
                        sp764 = var_s4;
                        sp58 = var_s1_2;
                        prompt_box_title_draw(arg0, var_s4, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 484 * 1u));
                        break;
                        case 14:
                            pp_st_s8(var_s1_2 + 0 * 1u, 1);
                        break;
                    }
                pp_st_s8(arg3, pp_ld_s8(var_s1_2 + 0 * 1u));
                if (pp_ld_s8(var_s1_2 + 0 * 1u) != 0)
                    {
                        pp_st_s32(var_s1_2 + 20 * 1u, 0);
                        pp_st_s8(arg1, pp_ld_s8(var_s1_2 + 1 * 1u));
                        pp_st_s8(arg2, pp_ld_s8(var_s1_2 + 2 * 1u));
block_58:
                        var_s0 = 0;
                        var_s1_3 = (u32)(sp5C + var_s4 * 44);
                        do
                            {
                                player_state_set(var_s0, (s32)pp_ld_s8(var_s1_3 + 4 * 1u));
                                player_mode_set(var_s0, (s32)pp_ld_s8(var_s1_3 + 8 * 1u));
                                var_s0 = var_s0 + 1;
                                var_s1_3 = var_s1_3 + 1 * 1u;
                            }
                        while (var_s0 != 4);
                        process_inputs();
                    }
            }
    }
}

PPRet pp_thunk_prompt_box_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_update((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_update = { "prompt_box_update", 0x800DD4ACu, "iiiii", 'v', 32, pp_thunk_prompt_box_update, 'g' };
