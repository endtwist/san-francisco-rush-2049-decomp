/*
 * hud_place_counter_draw — draws the "place/total" position counter for each car.
 *
 * Despite its name it is a position display for the whole race, not a finish handler. For each tracked car
 * (race_car_tracked) whose place is not locked it draws three characters: the car's
 * place as a digit (place + '1'), a "/" and the entrant count (the s16 at 0x801543CA,
 * plus '0'), for example "2/4". The first digit is drawn in the car's colour (table
 * at 0x80116168, 4 bytes per car) and the others in colour 1, each twice: first a
 * shadow at +1,+1 in colour 0. The font is 8 for one car and 5 for more (the last
 * character 5 or 6). Positions come from the layout table at 0x80115CA8. It always
 * returns 1, and draws nothing in attract mode (game state bit 8), with fewer than
 * two entrants, in game mode 1, or while the byte at 0x8016137C is 0.
 *
 * ROM: 0x80107AF4 (1000 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_font(s32 n);
s32 pp_hud_place_counter_draw(void);

static
void pp_font(s32 n)
{
    {
        rom_osRecvMesg(0x801461D0u, 0, 1);
        (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)n));
        rom_osSendMesg(0x801461D0u, 0, 0);
    }
}

s32 pp_hud_place_counter_draw(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 step;
        s32 p;
        s32 s6;
        s32 y0;
        s32 y1;
        u32 c;
        u32 car;
        u32 pos;
        if ((pp_ld_u32(0x801174B4u) & 8) || pp_ld_s16(0x801543CAu) < 2 || pp_ld_s32(0x8014A110u) == 1 || pp_ld_s8(0x8016137Cu) == 0)
            return 1;
        text_depth_set(0.0f);
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 1);
        pp_font(pp_ld_s16(0x80151AD0u) == 1 ? 8 : 5);
        step = font_char_width(56);
        pp_st_u8(_fp + 0 + 5 * 1u, 47);
        pp_st_u8(_fp + 0 + 6 * 1u, (u8)(pp_ld_s16(0x801543CAu) + 48));
        for (p = 0; p < pp_ld_s16(0x80151AD0u); p++)
            {
                if (rom_race_car_tracked((s16)p) == 0)
                    continue;
                car = 0x80152818u + (u32)(p * 952) * 1u;
                if (pp_ld_u8(car + 239 * 1u) == 1)
                    continue;
                pos = 0x80115CA8u + (u32)(pp_ld_s16(0x80151AD0u) * 32) * 1u + (u32)(p * 8) * 1u;
                y0 = pp_ld_s32(pos + (u32)-7 * 4u);
                s6 = pp_ld_s32(pos + (u32)-8 * 4u) - step;
                pp_st_u8(_fp + 0 + 4 * 1u, (u8)(pp_ld_u8(car + 238 * 1u) + 49));
                y1 = (s16)(y0 + 1);
                y0 = (s16)y0;
                for (c = _fp + 0 + 4 * 1u; c != _fp + 0 + 7 * 1u; c++)
                    {
                        pp_st_u8(_fp + 0 + 0 * 1u, pp_ld_u8(c));
                        pp_st_u8(_fp + 0 + 1 * 1u, 0);
                        if (c < _fp + 0 + 6 * 1u)
                            pp_font(pp_ld_s16(0x80151AD0u) == 1 ? 8 : 5);
                        else
                            pp_font(pp_ld_s16(0x80151AD0u) == 1 ? 5 : 6);
                        text_color_set(0);
                        text_draw((s32)(s16)(s6 + 1), y1, _fp + 0);
                        if (c == _fp + 0 + 4 * 1u)
                            {
                                u32 col = 0x80116168u + (u32)(p * 4) * 1u;
                                set_text_rgba(pp_ld_u8(col + 0 * 1u), pp_ld_u8(col + 1 * 1u), pp_ld_u8(col + 2 * 1u), 255);
                            }
                        else
                            text_color_set(1);
                        text_draw((s32)(s16)s6, y0, _fp + 0);
                        s6 = s6 + step;
                    }
            }
        pp_st_s32(0x80118E24u, 3);
        pp_st_s32(0x80118E20u, 0);
        text_depth_set(-1.0f);
        return 1;
    }
}

PPRet pp_thunk_hud_place_counter_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_place_counter_draw();
    return r;
}
const PPPortInfo pp_info_hud_place_counter_draw = { "hud_place_counter_draw", 0x80107AF4u, "", 'i', 32, pp_thunk_hud_place_counter_draw, 'g' };
