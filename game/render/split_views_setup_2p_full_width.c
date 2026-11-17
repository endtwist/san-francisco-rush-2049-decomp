/*
 * split_views_setup_2p_full_width — sets up the split-screen views for a given player count.
 *
 * Same job as split_views_setup_2p_narrow with a different layout for two players. With
 * count > 0 it stores the count at 0x80146204 and builds the views through
 * view_setup (0x800A5908): one full-screen view for 1 player; two full-width
 * views, top half and bottom half, for 2 players (field-of-view scale
 * 127/90); four quadrant views for 3 or 4 players (scales from 0x80123BDC..E8).
 * Each view gets a clip rectangle and an entry in the view table at 0x8017A510.
 * Returns the layout id at 0x8017A63C: 0 for one view, 1 for two, 2 for four.
 * The name does not describe it: no car is drawn.
 *
 * ROM: 0x800A6404 (2016 bytes)
 */
#include "pp_rt.h"

s32 pp_split_views_setup_2p_full_width(s32 count);

/* split_views_setup_2p_full_width @ 0x800A6404 */
s32 pp_split_views_setup_2p_full_width(s32 count)
{
    {
        s32 width;
        s32 height;
        if (count > 0)
            {
                pp_st_s8(0x80146204u, (s8)count);
                if (count == 1)
                    {
                        width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                        height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                        pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA30u), pp_ai(0x80149870u), pp_af(pp_ld_f32(0x80154188u)), pp_af(0.0f), pp_af((f32)width), pp_af((f32)height), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)));
                        pp_st_s16(0x80149870u + 0 /*Rectangle8.left*/, 0);
                        pp_st_s16(0x80149870u + 2 /*Rectangle8.top*/, 0);
                        pp_st_u32(0x8017A510u + 0 * 72u + 0 /*Descriptor72.first*/, 0x8011EA30u);
                        pp_st_u32(0x8017A510u + 0 * 72u + 4 /*Descriptor72.bounds*/, 0x80149870u);
                        pp_st_s16(0x80149870u + 4 /*Rectangle8.right*/, (s16)pp_ld_u16(0x8002AFC0u + 0 /*Dimension32.half*/ + 1 * 2u));
                        pp_st_s16(0x80149870u + 6 /*Rectangle8.bottom*/, (s16)pp_ld_u16(0x8002AFC4u + 0 /*Dimension32.half*/ + 1 * 2u));
                        pp_st_s8(0x8017A63Cu, 0);
                    }
                else
                    if (count == 2)
                        {
                            width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                            height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                            pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA40u), pp_ai(0x80149B00u), pp_af((pp_ld_f32(0x80154188u) * 127.0f) / 9.0e1f), pp_af(0.0f), pp_af((f32)width), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 4)));
                            height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                            width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                            pp_st_s16(0x80149B00u + 6 /*Rectangle8.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                            pp_st_s16(0x80149B00u + 4 /*Rectangle8.right*/, (s16)width);
                            pp_st_s16(0x80149B00u + 0 /*Rectangle8.left*/, 0);
                            pp_st_s16(0x80149B00u + 2 /*Rectangle8.top*/, 0);
                            pp_st_u32(0x8017A510u + 0 * 72u + 0 /*Descriptor72.first*/, 0x8011EA40u);
                            pp_st_u32(0x8017A510u + 0 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B00u);
                            pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(1), pp_ai(0x8011EA50u), pp_ai(0x80149B20u), pp_af((pp_ld_f32(0x80154188u) * 127.0f) / 9.0e1f), pp_af(0.0f), pp_af((f32)width), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height * 3, 4)));
                            height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                            pp_st_s16(0x80149B20u + 2 /*Rectangle8.top*/, (s16)(pp_div_s32(height, 2) + 1));
                            pp_st_s16(0x80149B20u + 0 /*Rectangle8.left*/, 0);
                            pp_st_u32(0x8017A510u + 1 * 72u + 0 /*Descriptor72.first*/, 0x8011EA50u);
                            pp_st_u32(0x8017A510u + 1 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B20u);
                            pp_st_s16(0x80149B20u + 6 /*Rectangle8.bottom*/, (s16)height);
                            pp_st_s16(0x80149B20u + 4 /*Rectangle8.right*/, (s16)pp_ld_u16(0x8002AFC0u + 0 /*Dimension32.half*/ + 1 * 2u));
                            pp_st_s8(0x8017A63Cu, 1);
                        }
                    else
                        if (count == 3 || count == 4)
                            {
                                width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                                height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(0), pp_ai(0x8011EA60u), pp_ai(0x80149B40u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BDCu)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width, 4) + 1)), pp_af((f32)(pp_div_s32(height, 4) + 1)));
                                width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                                height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                                pp_st_s16(0x80149B40u + 6 /*Rectangle8.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                                pp_st_s16(0x80149B40u + 4 /*Rectangle8.right*/, (s16)(pp_div_s32(width, 2) - 1));
                                pp_st_s16(0x80149B40u + 0 /*Rectangle8.left*/, 0);
                                pp_st_s16(0x80149B40u + 2 /*Rectangle8.top*/, 0);
                                pp_st_u32(0x8017A510u + 0 * 72u + 0 /*Descriptor72.first*/, 0x8011EA60u);
                                pp_st_u32(0x8017A510u + 0 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B40u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(1), pp_ai(0x8011EA70u), pp_ai(0x80149B58u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BE0u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)pp_div_s32(height, 2)), pp_af((f32)(pp_div_s32(width * 3, 4) - 2)), pp_af((f32)(pp_div_s32(height, 4) + 1)));
                                width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                                height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                                pp_st_s16(0x80149B58u + 6 /*Rectangle8.bottom*/, (s16)(pp_div_s32(height, 2) - 1));
                                pp_st_s16(0x80149B58u + 4 /*Rectangle8.right*/, (s16)width);
                                pp_st_s16(0x80149B58u + 0 /*Rectangle8.left*/, (s16)(pp_div_s32(width, 2) + 1));
                                pp_st_s16(0x80149B58u + 2 /*Rectangle8.top*/, 0);
                                pp_st_u32(0x8017A510u + 1 * 72u + 0 /*Descriptor72.first*/, 0x8011EA70u);
                                pp_st_u32(0x8017A510u + 1 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B58u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(2), pp_ai(0x8011EA80u), pp_ai(0x80149B68u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BE4u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)(pp_div_s32(height, 2) + 2)), pp_af((f32)(pp_div_s32(width, 4) + 1)), pp_af((f32)(pp_div_s32(height * 3, 4) + 2)));
                                height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                                width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                                pp_st_s16(0x80149B68u + 6 /*Rectangle8.bottom*/, (s16)height);
                                pp_st_s16(0x80149B68u + 4 /*Rectangle8.right*/, (s16)(pp_div_s32(width, 2) - 1));
                                pp_st_s16(0x80149B68u + 2 /*Rectangle8.top*/, (s16)(pp_div_s32(height, 2) + 1));
                                pp_st_s16(0x80149B68u + 0 /*Rectangle8.left*/, 0);
                                pp_st_u32(0x8017A510u + 2 * 72u + 0 /*Descriptor72.first*/, 0x8011EA80u);
                                pp_st_u32(0x8017A510u + 2 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B68u);
                                pp_call_v(0x800A5908u, "iiiffffff", "view_setup", 9, pp_ai(3), pp_ai(0x8011EA90u), pp_ai(0x80149B78u), pp_af(pp_ld_f32(0x80154188u) * pp_ld_f32(0x80123BE8u)), pp_af(0.0f), pp_af((f32)pp_div_s32(width, 2)), pp_af((f32)(pp_div_s32(height, 2) + 2)), pp_af((f32)(pp_div_s32(width * 3, 4) - 2)), pp_af((f32)(pp_div_s32(height * 3, 4) + 2)));
                                width = pp_ld_s32(0x8002AFC0u + 0 /*Dimension32.value*/);
                                height = pp_ld_s32(0x8002AFC4u + 0 /*Dimension32.value*/);
                                pp_st_s16(0x80149B78u + 2 /*Rectangle8.top*/, (s16)(pp_div_s32(height, 2) + 1));
                                pp_st_s16(0x80149B78u + 0 /*Rectangle8.left*/, (s16)(pp_div_s32(width, 2) + 1));
                                pp_st_u32(0x8017A510u + 3 * 72u + 0 /*Descriptor72.first*/, 0x8011EA90u);
                                pp_st_u32(0x8017A510u + 3 * 72u + 4 /*Descriptor72.bounds*/, 0x80149B78u);
                                pp_st_s16(0x80149B78u + 4 /*Rectangle8.right*/, (s16)width);
                                pp_st_s16(0x80149B78u + 6 /*Rectangle8.bottom*/, (s16)height);
                                pp_st_s8(0x8017A63Cu, 2);
                            }
            }
        return pp_ld_s8(0x8017A63Cu);
    }
}

PPRet pp_thunk_split_views_setup_2p_full_width(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_split_views_setup_2p_full_width((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_split_views_setup_2p_full_width = { "split_views_setup_2p_full_width", 0x800A6404u, "i", 'i', 32, pp_thunk_split_views_setup_2p_full_width, 'g' };
