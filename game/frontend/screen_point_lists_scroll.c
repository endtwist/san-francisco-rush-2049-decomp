/*
 * screen_point_lists_scroll — scrolls the four point lists of the screen background.
 *
 * Moves the points of the four lists at 0x80114628 by the per-list velocities (0x80114264 table, chosen by the player count 0x80151AD0) times the frame time (0x8002EB94), and wraps points that pass the
 * screen width or height (multiplied by 32).
 *
 * ROM: 0x800FC9F8 (1016 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

void pp_screen_point_lists_scroll(void);

void pp_screen_point_lists_scroll(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 slot;
        s32 i;
        u32 list;
        for (slot = 0; slot < 4; slot++)
            {
                list = pp_ld_u32(0x80114628u + (u32)slot * 4u);
                if (list != 0)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, 0.0f);
                        pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
                        for (i = 0; i < LDR(hud_options_x, list, count); i++)
                            {
                                ({ u32 _t1 = list + 20 /*.pts*/ + (u32)i * 20u + 0 /*.x*/; STR(hud_options_x, _t1, count, pp_cv_s16((f32)LDR(hud_options_x, _t1, count) + (pp_ld_f32(0x80114264u + (u32)(LD(g_nplayers) - 1) * 224u + 0 /*.slot*/ + (u32)slot * 56u + 16 /*.dx*/) * LD(tick_dt)) * (f32)(pp_ld_u16(pp_ld_u32(0x80114638u) + 16 /*.width*/) << 5))); });
                                ({ u32 _t2 = list + 20 /*.pts*/ + (u32)i * 20u + 2 /*.y*/; STR(hud_options_x, _t2, count, pp_cv_s16((f32)LDR(hud_options_x, _t2, count) + (pp_ld_f32(0x80114264u + (u32)(LD(g_nplayers) - 1) * 224u + 0 /*.slot*/ + (u32)slot * 56u + 20 /*.dy*/) * LD(tick_dt)) * (f32)(pp_ld_u16(pp_ld_u32(0x80114638u) + 18 /*.height*/) << 5))); });
                            }
                        for (i = 0; i < LDR(hud_options_x, list, count); i++)
                            {
                                if (pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 0 /*.x*/) >= (pp_ld_u16(pp_ld_u32(0x80114638u) + 16 /*.width*/) << 5))
                                    {
                                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) - 1.0f);
                                    }
                                if (pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 0 /*.x*/) <= (-pp_ld_u16(pp_ld_u32(0x80114638u) + 16 /*.width*/) << 5))
                                    {
                                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + 1.0f);
                                    }
                                if (pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 2 /*.y*/) >= (pp_ld_u16(pp_ld_u32(0x80114638u) + 18 /*.height*/) << 5))
                                    {
                                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) - 1.0f);
                                    }
                                if (pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 2 /*.y*/) <= (pp_ld_u16(pp_ld_u32(0x80114638u) + 18 /*.height*/) << 5))
                                    {
                                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + 1.0f);
                                    }
                            }
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) == -4.0f)
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(-pp_ld_u16(pp_ld_u32(0x80114638u) + 16 /*.width*/) << 5));
                            }
                        else
                            if (pp_ld_f32(_fp + 0 + 0 * 4u) == 4.0f)
                                {
                                    pp_st_f32(_fp + 0 + 0 * 4u, (f32)(pp_ld_u16(pp_ld_u32(0x80114638u) + 16 /*.width*/) << 5));
                                }
                            else
                                {
                                    pp_st_f32(_fp + 0 + 0 * 4u, (f32)0);
                                }
                        if (pp_ld_f32(_fp + 0 + 1 * 4u) == -4.0f)
                            {
                                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(-pp_ld_u16(pp_ld_u32(0x80114638u) + 18 /*.height*/) << 5));
                            }
                        else
                            if (pp_ld_f32(_fp + 0 + 1 * 4u) == 4.0f)
                                {
                                    pp_st_f32(_fp + 0 + 1 * 4u, (f32)(pp_ld_u16(pp_ld_u32(0x80114638u) + 18 /*.height*/) << 5));
                                }
                            else
                                {
                                    pp_st_f32(_fp + 0 + 1 * 4u, (f32)0);
                                }
                        for (i = 0; i < LDR(hud_options_x, list, count); i++)
                            {
                                ({ u32 _t7 = list + 20 /*.pts*/ + (u32)i * 20u + 0 /*.x*/; STR(hud_options_x, _t7, count, pp_cv_s16((f32)LDR(hud_options_x, _t7, count) + pp_ld_f32(_fp + 0 + 0 * 4u))); });
                                ({ u32 _t8 = list + 20 /*.pts*/ + (u32)i * 20u + 2 /*.y*/; STR(hud_options_x, _t8, count, pp_cv_s16((f32)LDR(hud_options_x, _t8, count) + pp_ld_f32(_fp + 0 + 1 * 4u))); });
                                pp_st_f32(0x80114264u + (u32)(LD(g_nplayers) - 1) * 224u + 0 /*.slot*/ + (u32)slot * 56u + 24 /*.xs*/ + (u32)i * 4u, (f32)pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 0 /*.x*/));
                                pp_st_f32(0x80114264u + (u32)(LD(g_nplayers) - 1) * 224u + 0 /*.slot*/ + (u32)slot * 56u + 40 /*.ys*/ + (u32)i * 4u, (f32)pp_ld_s16(list + 20 /*.pts*/ + (u32)i * 20u + 2 /*.y*/));
                            }
                        pp_st_s32(0x8011463Cu + (u32)(LD(g_nplayers) - 1) * 4u, 1);
                    }
            }
    }
}

PPRet pp_thunk_screen_point_lists_scroll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_screen_point_lists_scroll();
    return r;
}
const PPPortInfo pp_info_screen_point_lists_scroll = { "screen_point_lists_scroll", 0x800FC9F8u, "", 'v', 32, pp_thunk_screen_point_lists_scroll, 'g' };
