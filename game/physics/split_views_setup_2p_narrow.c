/*
 * split_views_setup_2p_narrow — sets up the split-screen views for a given player count.
 *
 * With players > 0 it stores the count at 0x80146204 and builds the views:
 * one full-screen view for 1 player; two views of three quarters of the
 * screen width stacked top and bottom for 2 players; four quadrant views for
 * 3 or 4 players (a field-of-view scale per quadrant from 0x80123BEC..F8).
 * Each view is made by view_setup (0x800A5908) and gets a clip rectangle and
 * an entry in the view table at 0x8017A510 (72 bytes each). Returns the layout
 * id kept at 0x8017A63C: 0 for one view, 1 for two, 2 for four. The name does
 * not describe it: no wheels are drawn.
 *
 * ROM: 0x800A6BE4 (2072 bytes)
 */
#include "pp_rt.h"

s32 pp_split_views_setup_2p_narrow(s32 players);

/* split_views_setup_2p_narrow @ 0x800A6BE4 */
s32 pp_split_views_setup_2p_narrow(s32 players)
{
    {
        s32 width;
        s32 height;
        if (players > 0)
            {
                pp_st_s8(0x80146204u, (s8)players);
                if (players == 1)
                    {
                        width = pp_ld_s32(0x8002AFC0u);
                        height = pp_ld_s32(0x8002AFC4u);
                        pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA30u), pp_ai(0x80149870u), pp_af(pp_ld_f32(0x80154188u)), pp_af(0.0f), pp_af((f32)width), pp_af((f32)height), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)));
                        pp_st_s16(0x80149870u + 0 /*ClipRect.left*/, 0);
                        pp_st_s16(0x80149870u + 2 /*ClipRect.top*/, 0);
                        pp_st_s16(0x80149870u + 4 /*ClipRect.right*/, (s16)pp_ld_s32(0x8002AFC0u));
                        pp_st_s16(0x80149870u + 6 /*ClipRect.bottom*/, (s16)pp_ld_s32(0x8002AFC4u));
                        pp_st_u32(0x8017A510u + 0 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA30u);
                        pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149870u);
                        pp_st_s8(0x8017A63Cu, 0);
                    }
                else
                    if (players == 2)
                        {
                            width = pp_ld_s32(0x8002AFC0u) * 3;
                            height = pp_ld_s32(0x8002AFC4u);
                            pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA40u), pp_ai(0x80149B00u), pp_af(pp_ld_f32(0x80154188u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 4)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width, 8) + 2)), pp_af((f32)pp_div_s32(height, 4)));
                            width = pp_ld_s32(0x8002AFC0u) * 3;
                            height = pp_ld_s32(0x8002AFC4u);
                            pp_st_s16(0x80149B00u + 0 /*ClipRect.left*/, 2);
                            pp_st_s16(0x80149B00u + 2 /*ClipRect.top*/, 0);
                            pp_st_s16(0x80149B00u + 4 /*ClipRect.right*/, (s16)(pp_div_s32(width, 4) + 2));
                            pp_st_s16(0x80149B00u + 6 /*ClipRect.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                            pp_st_u32(0x8017A510u + 0 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA40u);
                            pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149B00u);
                            pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(1), pp_ai(0x8011EA50u), pp_ai(0x80149B20u), pp_af(pp_ld_f32(0x80154188u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 4)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width, 8) + 2)), pp_af((f32)pp_div_s32(height * 3, 4)));
                            width = pp_ld_s32(0x8002AFC0u) * 3;
                            height = pp_ld_s32(0x8002AFC4u);
                            pp_st_s16(0x80149B20u + 0 /*ClipRect.left*/, 2);
                            pp_st_s16(0x80149B20u + 2 /*ClipRect.top*/, (s16)(pp_div_s32(height, 2) + 1));
                            pp_st_s16(0x80149B20u + 4 /*ClipRect.right*/, (s16)(pp_div_s32(width, 4) + 2));
                            pp_st_s16(0x80149B20u + 6 /*ClipRect.bottom*/, (s16)height);
                            pp_st_u32(0x8017A510u + 1 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA50u);
                            pp_st_u32(0x8017A510u + 1 * 72u + 4 /*ViewConfig.clip*/, 0x80149B20u);
                            pp_st_s8(0x8017A63Cu, 1);
                        }
                    else
                        if (players == 3 || players == 4)
                            {
                                width = pp_ld_s32(0x8002AFC0u);
                                height = pp_ld_s32(0x8002AFC4u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA60u), pp_ai(0x80149B40u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BECu)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width, 4) + 1)), pp_af((f32)(pp_div_s32(height, 4) + 1)));
                                width = pp_ld_s32(0x8002AFC0u);
                                height = pp_ld_s32(0x8002AFC4u);
                                pp_st_s16(0x80149B40u + 0 /*ClipRect.left*/, 0);
                                pp_st_s16(0x80149B40u + 2 /*ClipRect.top*/, 0);
                                pp_st_s16(0x80149B40u + 4 /*ClipRect.right*/, (s16)(pp_div_s32(width, 2) - 1));
                                pp_st_s16(0x80149B40u + 6 /*ClipRect.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                                pp_st_u32(0x8017A510u + 0 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA60u);
                                pp_st_u32(0x8017A510u + 0 * 72u + 4 /*ViewConfig.clip*/, 0x80149B40u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(1), pp_ai(0x8011EA70u), pp_ai(0x80149B58u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BF0u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width * 3, 4) - 2)), pp_af((f32)(pp_div_s32(height, 4) + 1)));
                                width = pp_ld_s32(0x8002AFC0u);
                                height = pp_ld_s32(0x8002AFC4u);
                                pp_st_s16(0x80149B58u + 0 /*ClipRect.left*/, (s16)(pp_div_s32(width, 2) + 1));
                                pp_st_s16(0x80149B58u + 2 /*ClipRect.top*/, 0);
                                pp_st_s16(0x80149B58u + 4 /*ClipRect.right*/, (s16)width);
                                pp_st_s16(0x80149B58u + 6 /*ClipRect.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                                pp_st_u32(0x8017A510u + 1 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA70u);
                                pp_st_u32(0x8017A510u + 1 * 72u + 4 /*ViewConfig.clip*/, 0x80149B58u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(2), pp_ai(0x8011EA80u), pp_ai(0x80149B68u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BF4u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)(pp_div_s32(height, 2) + 2)), pp_af((f32)(pp_div_s32(width, 4) + 1)), pp_af((f32)(pp_div_s32(height * 3, 4) + 2)));
                                width = pp_ld_s32(0x8002AFC0u);
                                height = pp_ld_s32(0x8002AFC4u);
                                pp_st_s16(0x80149B68u + 0 /*ClipRect.left*/, 0);
                                pp_st_s16(0x80149B68u + 2 /*ClipRect.top*/, (s16)(pp_div_s32(height, 2) + 1));
                                pp_st_s16(0x80149B68u + 4 /*ClipRect.right*/, (s16)(pp_div_s32(width, 2) - 1));
                                pp_st_s16(0x80149B68u + 6 /*ClipRect.bottom*/, (s16)height);
                                pp_st_u32(0x8017A510u + 2 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA80u);
                                pp_st_u32(0x8017A510u + 2 * 72u + 4 /*ViewConfig.clip*/, 0x80149B68u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(3), pp_ai(0x8011EA90u), pp_ai(0x80149B78u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BF8u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)(pp_div_s32(height, 2) + 2)), pp_af((f32)(pp_div_s32(width * 3, 4) - 2)), pp_af((f32)(pp_div_s32(height * 3, 4) + 2)));
                                width = pp_ld_s32(0x8002AFC0u);
                                height = pp_ld_s32(0x8002AFC4u);
                                pp_st_s16(0x80149B78u + 0 /*ClipRect.left*/, (s16)(pp_div_s32(width, 2) + 1));
                                pp_st_s16(0x80149B78u + 2 /*ClipRect.top*/, (s16)(pp_div_s32(height, 2) + 1));
                                pp_st_s16(0x80149B78u + 4 /*ClipRect.right*/, (s16)width);
                                pp_st_s16(0x80149B78u + 6 /*ClipRect.bottom*/, (s16)height);
                                pp_st_u32(0x8017A510u + 3 * 72u + 0 /*ViewConfig.viewport*/, 0x8011EA90u);
                                pp_st_u32(0x8017A510u + 3 * 72u + 4 /*ViewConfig.clip*/, 0x80149B78u);
                                pp_st_s8(0x8017A63Cu, 2);
                            }
            }
        return pp_ld_s8(0x8017A63Cu);
    }
}

PPRet pp_thunk_split_views_setup_2p_narrow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_split_views_setup_2p_narrow((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_split_views_setup_2p_narrow = { "split_views_setup_2p_narrow", 0x800A6BE4u, "i", 'i', 32, pp_thunk_split_views_setup_2p_narrow, 'g' };
