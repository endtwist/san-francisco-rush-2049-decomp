/*
 * race_countdown_numbers_draw — draws the race-start countdown number for each player.
 *
 * With show set, for each player (nplayers): a quad of four corner points is
 * built in front of the player's view. Its depth is the fractional part of
 * viGetTimeToDeadline() - 0.001 times 12, but at least 5; the corners (template
 * at 0x801140F8) are rotated by the view matrix with vec3_mul_mat3_signed and
 * offset by the view position. The first time, the texture "CNTDWN3" is looked
 * up (language index from lang - 1) and a polygon record is allocated into
 * 0x80154368[player]. Afterwards, when the countdown value (s16 0x80152032) has
 * dropped below the last drawn value (u16 0x801543A4), the last player's pass
 * loads the texture "CNTDWN%d" for the new number and plays sfx 75 (3), 76 (2)
 * or 77 (otherwise); every pass updates the polygon with poly_record_set. With
 * show clear the polygons are freed and the countdown value is reset to -1.
 *
 * ROM: 0x800B61FC (952 bytes)
 */
#include "pp_rt.h"

void pp_race_countdown_numbers_draw(s32 show);

void pp_race_countdown_numbers_draw(s32 show)
{
    PP_FRAME(_fp, 80);
    {
        s32 player;
        s32 i;
        u32 view;
        f32 t;
        f32 size;
        for (player = 0; player < pp_ld_s16(0x80151AD0u); player++)
            {
                if (show)
                    {
                        view = 0x80150B70u + (u32)player * 152u;
                        t = pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0) - 0.001f;
                        size = (t - (f32)pp_f2i_s32(t)) * 12.0f;
                        if (size < 5.0f)
                            size = 5.0f;
                        for (i = 0; i < 4; i++)
                            {
                                pp_st_f32(0x801140F8u + (u32)i * 12u + 2 * 4u, size);
                                pp_call_v(0x8008C544u, "iii", "vec3_mul_mat3_signed", 3, pp_ai(0x801140F8u + (u32)i * 12u), pp_ai(_fp + 0 + (u32)i * 12u), pp_ai(view + 48 /*.matrix*/));
                                pp_st_f32(_fp + 0 + (u32)i * 12u + 0 * 4u, pp_ld_f32(_fp + 0 + (u32)i * 12u + 0 * 4u) + pp_ld_f32(view + 36 /*.pos*/ + 0 * 4u));
                                pp_st_f32(_fp + 0 + (u32)i * 12u + 1 * 4u, pp_ld_f32(_fp + 0 + (u32)i * 12u + 1 * 4u) + pp_ld_f32(view + 36 /*.pos*/ + 1 * 4u));
                                pp_st_f32(_fp + 0 + (u32)i * 12u + 2 * 4u, pp_ld_f32(_fp + 0 + (u32)i * 12u + 2 * 4u) + pp_ld_f32(view + 36 /*.pos*/ + 2 * 4u));
                            }
                        if (pp_ld_u32(0x80154368u + (u32)player * 4u) == 0)
                            {
                                (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x80120288u), pp_ai(0x80154398u), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                                pp_st_u32(0x80154368u + (u32)player * 4u, pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(_fp + 0 + 0 * 12u), pp_ai(pp_ld_u16(0x80154398u)), pp_ai(0x801140F4u), pp_ai((u16)((1 << player) | 33472)), pp_ai(1)));
                                pp_st_u16(0x801543A4u, 4);
                            }
                        else
                            if (pp_ld_s16(0x80152032u) < pp_ld_u16(0x801543A4u))
                                {
                                    if (player + 1 == pp_ld_s16(0x80151AD0u))
                                        {
                                            (s32)pp_call_i(0x80004990u, "iii", "sprintf", 3, pp_ai(_fp + 48), pp_ai(0x80120290u), pp_ai((u32)(s32)pp_ld_s16(0x80152032u)));
                                            (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(_fp + 48), pp_ai(0x80154398u), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                                            pp_st_u16(0x801543A4u, (u16)pp_ld_s16(0x80152032u));
                                            if (pp_ld_s16(0x80152032u) == 3)
                                                {
                                                    (s32)pp_call_i(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai(75), pp_ai(0), pp_ai(1), pp_ai(0));
                                                }
                                            else
                                                if (pp_ld_s16(0x80152032u) == 2)
                                                    {
                                                        (s32)pp_call_i(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai(76), pp_ai(0), pp_ai(1), pp_ai(0));
                                                    }
                                                else
                                                    {
                                                        (s32)pp_call_i(0x800B61A8u, "iiii", "sfx_play", 4, pp_ai(77), pp_ai(0), pp_ai(1), pp_ai(0));
                                                    }
                                        }
                                    pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(pp_ld_u32(0x80154368u + (u32)player * 4u)), pp_ai(4), pp_ai(_fp + 0 + 0 * 12u), pp_ai(pp_ld_u16(0x80154398u)), pp_ai(0x801140F4u), pp_ai(0), pp_ai(1));
                                    ({ u32 _t4 = pp_ld_u32(0x80154368u + (u32)player * 4u) + 2 /*.flags*/; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) & 32767)); });
                                }
                            else
                                {
                                    pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(pp_ld_u32(0x80154368u + (u32)player * 4u)), pp_ai(4), pp_ai(_fp + 0 + 0 * 12u), pp_ai(pp_ld_u16(0x80154398u)), pp_ai(0x801140F4u), pp_ai(0), pp_ai(1));
                                }
                    }
                else
                    if (pp_ld_u32(0x80154368u + (u32)player * 4u) != 0)
                        {
                            pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai(pp_ld_u32(0x80154368u + (u32)player * 4u)));
                            pp_st_u32(0x80154368u + (u32)player * 4u, 0);
                            pp_st_s16(0x80152032u, -1);
                        }
            }
    }
}

PPRet pp_thunk_race_countdown_numbers_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_countdown_numbers_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_countdown_numbers_draw = { "race_countdown_numbers_draw", 0x800B61FCu, "i", 'v', 32, pp_thunk_race_countdown_numbers_draw, 'g' };
