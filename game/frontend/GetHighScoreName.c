/*
 * GetHighScoreName — one player's high-score name entry.
 *
 * Reads the player's controller words (repeat 0x80149784, pressed 0x8015694C) to move through the letter grid and edit the name in the entry buffers (0x80143A50, 0x80144010, 0x801424F0, 0x80144C40), with the
 * usual sounds, and checks the name with FilterBadChars; the entry times out when the deadline passes. When it is accepted the name is added to the name table (name_table_find_or_add).
 *
 * ROM: 0x800F207C (1684 bytes)
 */
#include "pp_rt.h"

void pp_GetHighScoreName(s32 player);

void pp_GetHighScoreName(s32 player)
{
    {
        s32 row;
        s32 place;
        u32 input;
        u32 name;
        input = 0x8014A118u + (u32)player * 76u;
        if (pp_ld_u32(input + 12 /*InputRecord.repeated*/) & 1024)
            {
                pp_call_v(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai(pp_ld_u32(input + 12 /*InputRecord.repeated*/)));
                if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -1)
                    pp_st_s16(0x80144010u + (u32)player * 2u, 52);
                else
                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -2)
                        pp_st_s16(0x80144010u + (u32)player * 2u, 49);
                    else
                        if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -3)
                            pp_st_s16(0x80144010u + (u32)player * 2u, 46);
                        else
                            if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 3)
                                pp_st_s16(0x80144010u + (u32)player * 2u, -3);
                            else
                                if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 6)
                                    pp_st_s16(0x80144010u + (u32)player * 2u, -2);
                                else
                                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 9)
                                        pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                                    else
                                        pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) - 9));
            }
        else
            if (pp_ld_u32(input + 12 /*InputRecord.repeated*/) & 2048)
                {
                    pp_call_v(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai(pp_ld_u32(input + 12 /*InputRecord.repeated*/)));
                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -1)
                        pp_st_s16(0x80144010u + (u32)player * 2u, 7);
                    else
                        if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -2)
                            pp_st_s16(0x80144010u + (u32)player * 2u, 4);
                        else
                            if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -3)
                                pp_st_s16(0x80144010u + (u32)player * 2u, 1);
                            else
                                if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 45)
                                    pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) + 9));
                                else
                                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 48)
                                        pp_st_s16(0x80144010u + (u32)player * 2u, -3);
                                    else
                                        if (pp_ld_s16(0x80144010u + (u32)player * 2u) < 51)
                                            pp_st_s16(0x80144010u + (u32)player * 2u, -2);
                                        else
                                            pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                }
            else
                if (pp_ld_u32(input + 12 /*InputRecord.repeated*/) & 4096)
                    {
                        pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai(pp_ld_u32(input + 12 /*InputRecord.repeated*/)));
                        if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -1)
                            pp_st_s16(0x80144010u + (u32)player * 2u, -2);
                        else
                            if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -2)
                                pp_st_s16(0x80144010u + (u32)player * 2u, -3);
                            else
                                if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -3)
                                    pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                                else
                                    if (pp_rem_s32(pp_ld_s16(0x80144010u + (u32)player * 2u), 9) == 0)
                                        pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) + 8));
                                    else
                                        pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) - 1));
                    }
                else
                    if (pp_ld_u32(input + 12 /*InputRecord.repeated*/) & 8192)
                        {
                            pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai(pp_ld_u32(input + 12 /*InputRecord.repeated*/)));
                            if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -1)
                                pp_st_s16(0x80144010u + (u32)player * 2u, -3);
                            else
                                if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -2)
                                    pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                                else
                                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -3)
                                        pp_st_s16(0x80144010u + (u32)player * 2u, -2);
                                    else
                                        if (pp_rem_s32(pp_ld_s16(0x80144010u + (u32)player * 2u), 9) == 8)
                                            pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) - 8));
                                        else
                                            pp_st_s16(0x80144010u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144010u + (u32)player * 2u) + 1));
                        }
        if ((pp_ld_u32(input + 4 /*InputRecord.pressed*/) & 3) || (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))
            {
                pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai(pp_ld_u32(input + 4 /*InputRecord.pressed*/)));
                if ((pp_ld_u32(input + 4 /*InputRecord.pressed*/) & 1) || (s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0))
                    {
                        pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                    }
                if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -2)
                    {
                        if (pp_ld_s16(0x80144C40u + (u32)player * 2u) > 0)
                            {
                                pp_st_s16(0x80144C40u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144C40u + (u32)player * 2u) - 1));
                                pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, 0);
                            }
                    }
                else
                    if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -1)
                        {
                            while (pp_ld_u8(0x80143A50u + (u32)player * 13u + (u32)(pp_ld_s16(0x80144C40u + (u32)player * 2u) - 1) * 1u) == 32)
                                {
                                    pp_st_s16(0x80144C40u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144C40u + (u32)player * 2u) - 1));
                                    pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, 0);
                                }
                            name = 0x80143A50u + (u32)player * 13u;
                            (u8)pp_call_i(0x800F084Cu, "i", "FilterBadChars", 1, pp_ai((u32)(s32)name));
                            pp_st_s8(0x80143F18u + (u32)player * 1u, 0);
                            pp_st_s32(0x801424F0u + (u32)player * 4u, pp_st_s32(0x801148D4u + pp_ld_u8(input + 1 /*InputRecord.player_id*/) * 4u, (s16)pp_call_i(0x800F1D04u, "i", "name_table_find_or_add", 1, pp_ai(name))));
                            for (row = 0; row < 3; row++)
                                {
                                    for (place = 0; place < 5; place++)
                                        {
                                            if (pp_ld_s8(0x80151AC0u + (u32)row * 5u + (u32)place * 1u) == player)
                                                {
                                                    pp_st_s32(0x80151690u + (u32)pp_ld_s16(0x80142528u) * 60u + (u32)row * 20u + (u32)place * 4u, pp_ld_s32(0x801424F0u + (u32)player * 4u));
                                                }
                                        }
                                }
                        }
                    else
                        if (pp_ld_s16(0x80144C40u + (u32)player * 2u) < 12 && (pp_ld_s16(0x80144010u + (u32)player * 2u) != -3 || pp_ld_s16(0x80144C40u + (u32)player * 2u) > 0))
                            {
                                if (pp_ld_s16(0x80144010u + (u32)player * 2u) == -3)
                                    {
                                        pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, 32);
                                    }
                                else
                                    {
                                        pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, pp_ld_u8(pp_ld_u32(0x80117420u) + (u32)pp_ld_s16(0x80144010u + (u32)player * 2u) * 1u));
                                    }
                                pp_st_s16(0x80144C40u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144C40u + (u32)player * 2u) + 1));
                                pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, 0);
                                if (pp_ld_s16(0x80144C40u + (u32)player * 2u) == 12)
                                    pp_st_s16(0x80144010u + (u32)player * 2u, -1);
                            }
            }
        else
            if (pp_ld_u32(input + 4 /*InputRecord.pressed*/) & 4)
                {
                    pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai(pp_ld_u32(input + 4 /*InputRecord.pressed*/)));
                    if (pp_ld_s16(0x80144C40u + (u32)player * 2u) > 0)
                        {
                            pp_st_s16(0x80144C40u + (u32)player * 2u, (s16)(pp_ld_s16(0x80144C40u + (u32)player * 2u) - 1));
                            pp_st_u8(0x80143A50u + (u32)player * 13u + (u32)pp_ld_s16(0x80144C40u + (u32)player * 2u) * 1u, 0);
                        }
                }
    }
}

PPRet pp_thunk_GetHighScoreName(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_GetHighScoreName((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_GetHighScoreName = { "GetHighScoreName", 0x800F207Cu, "i", 'v', 32, pp_thunk_GetHighScoreName, 'g' };
