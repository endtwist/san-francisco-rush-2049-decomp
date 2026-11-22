/*
 * hud_player_name_anim — blit callback that draws each player's name.
 *
 * For each player record (0x8014A118) whose pak slot (0x80144030 + 772 * port) is not flagged, draws one name string at the split-screen anchor
 * table 0x80115FA8. It hides itself (UpdateBlit) while game state bit 0x400000 does not match its hide byte, re-reads the player count after each
 * text draw, and ends with the text justify words set to 0 and 3.
 *
 * ROM: 0x80106B3C (600 bytes)
 * Native: the blit is a `Blit *`; the anchors are hud_name_pos (flat entry n * 4 + i - 4: the table starts at n = 1), the string is the language string at +0x388 of lang_text.strs (native/nat_str.h)
 * passed to the callees as its address; the pak slot of a player is the second byte of players[i].car as the original reads it (PlayerRec.car is the word whose
 * bytes the state map names car and port); the lock is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_text_color_set(s32 mode);

s32 pp_hud_player_name_anim(Blit *blt);

static void font_lock_set(u32 lock, s32 v)
{
    rom_osRecvMesg(lock, 0, 1);
    text_font_set(v);
    rom_osSendMesg(lock, 0, 0);
}

s32 pp_hud_player_name_anim(Blit *blt)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    u32 h = gstate & 0x400000u;
    s32 hide = blt->hide;
    u32 name;
    u32 w;
    u32 lim;
    s32 n;
    s32 i;

    if ((s32)h != hide) {
        blt->hide = (s8)(u8)h;
        UpdateBlit(nat_map_n64(blt));
        hide = blt->hide;
    }
    if (hide != 0) {
        blt->anim_func = 0;
        return 0;
    }
    justify = 1;
    justify_v = 1;
    font_lock_set(lock, 0xB);
    name = nat_map_n64(nat_str_entry(lang_text.strs, 0x388));
    w = (u32)text_width(name, -1);
    n = nplayers;
    lim = n >= 3 ? 160 : n >= 2 ? 240 : 320;
    if (lim + 8 < w) {
        font_lock_set(lock, 0xC);
        n = nplayers;
    }
    for (i = 0; i < n; i++) {
        s32 port;
        const HudNameSlot *at;

        if (!(gstate & 0x200000u)) continue;
        if (walk_disable != 0) continue;
        port = (s32)(((u32)NAT_AT(players, i).car >> 16) & 0xFF);
        if (NAT_AT(paks, port).rumble_pak != 0) continue;
        at = &NAT_AT(hud_name_pos, n * 4 + i - 4);
        pp_text_color_set(NAT_AT(arr_801146AC, i));
        text_draw((s32)(s16)at->x, (s32)(s16)at->y, name);
        n = nplayers;
    }
    justify_v = 3;
    justify = 0;
    return 1;
}

PPRet pp_thunk_hud_player_name_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_player_name_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_player_name_anim = { "hud_player_name_anim", 0x80106B3Cu, "i", 'i', 32, pp_thunk_hud_player_name_anim, 'o' };
