/*
 * hud_elapsed_bg_anim — visibility and layout of the elapsed-time background blit.
 *
 * Hidden when its mode (anim_id: 1 or 2) does not suit the player count (1 only below two players, 2 only from two), or when game state bit 8
 * is set, the race is not running (0x400000) or the clock is off (clock_on). Otherwise it measures the digit widths (characters 56 and 58) with font
 * 1 or 2, centres the blit on the anchor from elapsed_bg_pos, sets its state to 100 and its alpha from unk_80116187 and calls UpdateBlit.
 *
 * ROM: 0x801073D8 (580 bytes)
 * Native: the blit is a Blit record; the anchor of a player count is elapsed_bg_pos[players - 1] (a count outside 1..4 is a fault: NAT_AT).
 * The font calls and UpdateBlit are callees that still take N64 addresses and values (the lock queue 0x801461D0 is a platform object).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
s32 pp_font_char_width(u16 id);

s32 pp_hud_elapsed_bg_anim(Blit *blit);

s32 pp_hud_elapsed_bg_anim(Blit *blit)
{
    s32 disabled;
    s32 width56;
    s32 width58;
    s8 old_spacing;
    const SpeedoSlot *anchor;

    disabled = (blit->anim_id == 1 && nplayers >= 2) || (blit->anim_id == 2 && nplayers < 2);
    if (disabled != blit->hide) {
        blit->hide = (s8)disabled;
        UpdateBlit(nat_map_n64(blit));
    }
    if (blit->hide) {
        blit->anim_func = 0;
        return 1;
    }
    disabled = (gstate & 8) != 0 || (gstate & 0x400000) == 0 || clock_on == 0;
    if (disabled != blit->hide) {
        blit->hide = (s8)disabled;
        UpdateBlit(nat_map_n64(blit));
    }
    if (blit->hide) {
        return 1;
    }
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(nplayers == 1 ? 1 : 2);
    rom_osSendMesg(0x801461D0u, 0, 0);
    width56 = pp_font_char_width(56) + 1;
    old_spacing = (s8)text_spacing_set(0);
    width58 = pp_font_char_width(58) + 1;
    text_spacing_set(old_spacing);
    anchor = &NAT_AT(elapsed_bg_pos, nplayers - 1);
    blit->x = (s16)(anchor->x - (width56 * 7 + width58 * 2) / 2);
    blit->y = (s16)(anchor->y - 1);
    blit->state = 100;
    blit->alpha = unk_80116187;
    UpdateBlit(nat_map_n64(blit));
    return 1;
}

PPRet pp_thunk_hud_elapsed_bg_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_elapsed_bg_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_elapsed_bg_anim = { "hud_elapsed_bg_anim", 0x801073D8u, "i", 'i', 32, pp_thunk_hud_elapsed_bg_anim, 'g' };
