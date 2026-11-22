/*
 * hud_laptime_popup_anim — draws the lap-time popup of each player.
 *
 * Draws a nine-glyph time for each player who has just finished a lap, fading it over the last 3 seconds with screen_fade_set(t * 255 / 3), and ends
 * each player's glyph loop with screen_fade_set(-1.0), which clears the fade again.
 *
 * ROM: 0x801084D4 (1500 bytes)
 * Native: the blit argument is not used. The timers are laptime_timer[], the lap times split_time[], the anchors laptime_pos[]. The digits and the
 * one-glyph string are locals; the glyph string is given a stack address for the text_draw calls (nat_local_addr). A player count outside 1..4 is a
 * fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "rom_calls.h"
s32 pp_font_char_width(u16 id);
void pp_text_depth_set(f32 value);

s32 pp_hud_laptime_popup_anim(Blit *blit);

s32 pp_hud_laptime_popup_anim(Blit *blit)
{
    u8 digits[9];
    u8 glyph[2] = { 0, 0 };
    u32 glyph_addr;
    s32 i;
    s32 j;
    s32 ms;
    s32 width1;
    s32 width2;
    s32 half_width;
    s32 y;
    s32 px;
    s8 old_spacing;
    f32 t;
    const SpeedoSlot *anchor;

    (void)blit;
    if ((gstate & 8) || clock_on == 0) {
        return 1;
    }
    pp_text_depth_set((f32)0);
    justify_v = 3;
    justify = 1;
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(nplayers == 1 ? 1 : 2);
    rom_osSendMesg(0x801461D0u, 0, 0);
    width1 = (u8)pp_font_char_width(56) + 1;
    old_spacing = (s8)text_spacing_set(0);
    width2 = (u8)pp_font_char_width(58) + 1;
    text_spacing_set(old_spacing);
    glyph_addr = nat_local_addr(glyph, sizeof glyph);
    for (i = 0; i < nplayers; i++) {
        if (walk_disable == 0) {
            NAT_AT(laptime_timer, i) = NAT_AT(laptime_timer, i) - tick_dt;
        }
        t = NAT_AT(laptime_timer, i);
        if (t <= 0.0f || NAT_AT(game_car, i).place_locked_EF == 1) {
            laptime_timer[i] = 0.0f;
            continue;
        }
        half_width = (6 * width1 + 2 * width2) / 2;
        ms = pp_f2i_s32(NAT_AT(split_time, i) * 1.0e3f);
        ms = ms < 0 ? 0 : ms;
        digits[0] = (u8)(ms / 600000 + 48);
        digits[1] = (u8)((ms / 60000) % 10 + 48);
        digits[2] = 58;
        digits[3] = (u8)((ms / 10000) % 6 + 48);
        digits[4] = (u8)((ms / 1000) % 10 + 48);
        digits[5] = 46;
        digits[6] = (u8)((ms / 100) % 10 + 48);
        digits[7] = (u8)((ms / 10) % 10 + 48);
        digits[8] = (u8)(ms % 10 + 48);
        glyph[1] = 0;
        if (t < 3.0f) {
            screen_fade_set((f32)pp_f2i_s32((t * 255.0f) / 3.0f));
        }
        anchor = &NAT_AT(laptime_pos, (nplayers - 1) * 4 + i);
        y = (s16)anchor->y;
        px = anchor->x - half_width;
        for (j = 0; j < 9; j++) {
            glyph[0] = digits[j];
            if (digits[j] != 58 && digits[j] != 46) {
                glyph[0] = 56;
                text_color_set(0);
                text_draw((s16)px, (s16)y, glyph_addr);
                glyph[0] = digits[j];
            }
            text_color_set(22);
            text_draw((s16)px, (s16)y, glyph_addr);
            if (j == 1 || j == 2 || j == 4 || j == 5) {
                px = px + (width1 + width2) / 2;
            } else {
                px = px + width1;
            }
        }
        /* ROM 0x80108A18..0x80108A20: after the 9 glyphs, screen_fade_set(-1.0f) */
        screen_fade_set(-1.0f);
    }
    nat_local_release(glyph);
    justify_v = 3;
    justify = 0;
    pp_text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_hud_laptime_popup_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_laptime_popup_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_laptime_popup_anim = { "hud_laptime_popup_anim", 0x801084D4u, "i", 'i', 32, pp_thunk_hud_laptime_popup_anim, 'g' };
