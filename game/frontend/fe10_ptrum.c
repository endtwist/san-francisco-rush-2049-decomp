/*
 * fe10_ptrum — the RUMBLE PAK page of the pause menu.
 *
 * pause_rumble_status_draw is the blit's draw callback (called by the blit list runner 0x800A08D8; returns 1). It is hidden unless the pause kind is 6 (updating the blit's hide byte and UpdateBlit on a change).
 * Otherwise it checks whether every player has a pak; with none it draws the "no rumble pak" line centred on the pause position of the first four-slot group, then for each player draws the player's name and the pak status line
 * (without a pak, with one) centred on the player's layout position, in the player's colour.
 *
 * Native: the blit is a `Blit *` (hide at +0x1A); the pause kind is walk_disable (the model's name for the word the pause screens set); the
 * layout positions are pause_pos[4 * (humans - 1) + player] (x is read as the halfword the original reads, the low half of the word); the
 * lines are entries of the string table lang_text.strs (native/nat_str.h); the player's name is the profile slot's name; the lock is arr_801461C0[4].
 *
 * ROM: 0x8010BC84 (928 bytes)  pause_rumble_status_draw
 
 *
 * dc-direct: 0x80094EC8=hud/UpdateBlit.c, 0x800B3F50=frontend/text_line_height.c, 0x800B3FA4=frontend/text_width.c, 0x800B4200=frontend/text_font_set.c, 0x800B65B4=frontend/text_depth_set.c, 0x800B71D4=frontend/text_draw.c, 0x800B74A0=frontend/text_color_set.c
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"

#define PAUSE_KIND walk_disable
#define PAUSE_KIND_RUMBLE 6
#define PLAYER_TEXT_COLOR arr_801146AC
#define TEXT_NO_PAK_ANY 0x388u   /* byte offsets in the string table of the lines this page draws */
#define TEXT_PAK_NO     0x2A8u
#define TEXT_PAK_YES    0x2ACu
#define FONT_STATUS 0xA
#define FONT_PLAYERS 0xB

void pp_UpdateBlit(Blit *spr);
void pp_text_depth_set(f32 value);
s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
s32 pp_text_width(const u8 *str, s16 maxlen);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s16 pp_text_line_height(void);
s32 pp_pause_rumble_draw(Blit *blit);

static void font_lock_set(s32 font)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);

    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(font);
    rom_osSendMesg(lock, 0, 0);
}

/* text s centred on x: x - (width >> 1), both coordinates s16 */
static void text_draw_centred(s32 x, s32 y, const u8 *s)
{
    u32 width = (u32)pp_text_width(s, -1);

    pp_text_draw((s16)((u32)x - (width >> 1)), (s16)y, s);
}

s32 pp_pause_rumble_draw(Blit *blit)
{
    s32 hidden = PAUSE_KIND != PAUSE_KIND_RUMBLE;
    s32 all_have_pak = 1;
    s32 humans;
    s32 p;

    if (hidden != blit->hide) {
        blit->hide = (s8)hidden;
        pp_UpdateBlit(blit);
    }
    if (blit->hide != 0)
        return 1;
    pp_text_depth_set(0.0f);
    humans = num_humans;
    for (p = 0; p < humans; p++) {
        if (NAT_AT(paks, NAT_AT(players, p).port).rumble_pak == 0)
            all_have_pak = 0;
    }
    if (!all_have_pak) {
        s32 x;
        s32 y;

        font_lock_set(FONT_STATUS);
        x = (s16)pause_pos[1].x;
        y = (s16)(pause_pos[1].y - pp_text_line_height() / 2);
        pp_text_color_set(0x16);
        text_draw_centred(x, y, nat_str_entry(lang_text.strs, TEXT_NO_PAK_ANY));
    }
    font_lock_set(FONT_PLAYERS);
    pp_text_color_set(1);
    for (p = 0; p < num_humans; p++) {
        const PausePos *at = &NAT_AT(pause_pos, 4 * (num_humans - 1) + p);
        s32 x = (s16)at->x;
        s32 y = (s16)(at->y - pp_text_line_height());
        const u8 *status;

        pp_text_color_set((s32)PLAYER_TEXT_COLOR[p]);
        text_draw_centred(x, y, NAT_AT(players, p).handle_48->object->name);
        y = (s16)(y + pp_text_line_height());
        status = nat_str_entry(lang_text.strs, NAT_AT(paks, NAT_AT(players, p).port).rumble_pak == 0 ? TEXT_PAK_NO : TEXT_PAK_YES);
        pp_text_color_set(1);
        text_draw_centred(x, y, status);
    }
    pp_text_depth_set(-1.0f);
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_rum(const PPArg *a) { RET0; r.i = (u32)pp_pause_rumble_draw((Blit *)nat_ptr(a[0].v.i)); return r; }
static const PPPortInfo e_8010BC84 = { "pause_rumble_status_draw", 0x8010BC84u, "i", 'i', 32, t_rum, 'h' };
const PPPortInfo *const fe10_ptrum_entries[] = { &e_8010BC84, NULL };
