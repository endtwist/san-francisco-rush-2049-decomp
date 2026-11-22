/*
 * hud_laptime_box_anim — blit callback of the lap-time box.
 *
 * Its player index is anim_id. Hidden when the index is beyond the player count (also clearing anim_func), when game state bit 8 is set, the clock is off
 * (clock_on), the player's lap timer (laptime_timer[index]) is 0 or the player's car is finished; each change of the hide byte calls UpdateBlit.
 * When shown it sizes and places the box for the player.
 *
 * ROM: 0x80108154 (896 bytes)
 * Native: the blit is a Blit record; the timer is a native f32. The original tests the timer through its first byte (the high byte of the
 * big-endian word: sign, exponent bits) read as an unsigned byte, so the box hides when the timer's bits are below 0x01000000 (zero, tiny
 * positive); that byte is the top 8 bits of nat_f32_bits. The blit's image word holds the N64 address of the player's fade colour record
 * (laptime_color[player], nat_map_n64) and the record's alpha is what the blit takes. The anchor is laptime_pos[(players - 1) * 4 + player].
 * A player index outside the tables (negative, or four and above in the tables of four) is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
s32 pp_font_char_width(u16 id);

s32 pp_hud_laptime_box_anim(Blit *blit);

s32 pp_hud_laptime_box_anim(Blit *blit)
{
    s32 player = (s32)blit->anim_id;
    s32 hide;
    s32 width56;
    s32 width58;
    s8 old_spacing;
    f32 timer;
    s32 alpha;
    s16 text_width;
    const SpeedoSlot *anchor;
    LapColor *color;

    if (player >= nplayers) {
        blit->anim_func = 0;
        if (blit->hide != 1) {
            blit->hide = 1;
            UpdateBlit(nat_map_n64(blit));
        }
        return 1;
    }
    hide = (gstate & 8) != 0;
    if (!hide) {
        hide = clock_on == 0;
        if (!hide) {
            hide = (nat_f32_bits(NAT_AT(laptime_timer, player)) >> 24) == 0;
            if (!hide) {
                hide = NAT_AT(game_car, player).place_locked_EF == 1;
            }
        }
    }
    if (hide != blit->hide) {
        blit->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blit));
    }
    if (blit->hide != 0) {
        return 1;
    }
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(nplayers == 1 ? 1 : 2);
    rom_osSendMesg(0x801461D0u, 0, 0);
    width56 = pp_font_char_width(56) + 1;
    old_spacing = (s8)text_spacing_set(0);
    width58 = pp_font_char_width(58) + 1;
    text_spacing_set(old_spacing);
    timer = laptime_timer[player];
    color = &NAT_AT(laptime_color, player);
    if (timer < 3.0f) {
        f32 scaled = (timer * 192.0f) / 3.0f;

        alpha = pp_f2i_s32(scaled);
        if (alpha < 0) {
            alpha = -1;
        }
        color->alpha = (u8)alpha;
    } else {
        color->alpha = 192;
    }
    anchor = &NAT_AT(laptime_pos, (nplayers - 1) * 4 + player);
    text_width = (s16)(width56 * 7 + width58 * 2);
    blit->x = (s16)(anchor->x - text_width / 2);
    blit->width = text_width;
    blit->y = (s16)anchor->y;
    blit->height = (s16)text_line_height();
    blit->state = 100;
    blit->image = nat_map_n64(color);
    blit->alpha = color->alpha;
    UpdateBlit(nat_map_n64(blit));
    return 1;
}

PPRet pp_thunk_hud_laptime_box_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_laptime_box_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_laptime_box_anim = { "hud_laptime_box_anim", 0x80108154u, "i", 'i', 32, pp_thunk_hud_laptime_box_anim, 'g' };
