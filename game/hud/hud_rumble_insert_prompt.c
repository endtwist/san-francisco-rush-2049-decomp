/*
 * hud_rumble_insert_prompt — shows the INSERT RUMBLE PAK message box for players without a pak.
 *
 * Measures the message (string table +904) with font 11, or font 12 when it is wider than the screen. For each player, in a running race
 * (game state 0x200000) with the walker enabled and the player's pak byte (0x80144036 + 772 * port) zero, it creates a box around the player's
 * anchor (once); otherwise it clears the box handle and its sound handles.
 *
 * ROM: 0x80106874 (712 bytes)
 * Native: the blit is a `Blit *`; the anchors are hud_name_pos (flat entry n * 4 + i - 4: the table starts at n = 1), the box handles rumble_box, the message the language string at +904 of lang_text.strs
 * (native/nat_str.h); the pak slot of a player is the second byte of players[i].car as the original reads it (the word the state map names car and port);
 * the lock is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#include "frontend/text_native.h"
#include "hud/blit_native.h"

s32 pp_hud_rumble_insert_prompt(Blit *blt);

s32 pp_hud_rumble_insert_prompt(Blit *blt)
{
    const u8 *message = nat_str_entry(lang_text.strs, 904);
    s32 width;
    s32 limit;
    s32 line;
    s32 count;
    s32 i;
    s32 result;

    pp_text_font_set_locked(11);
    width = pp_text_width(message, -1);
    if (nplayers >= 3) {
        limit = 160;
    } else {
        limit = nplayers >= 2 ? 240 : 320;
    }
    if (limit + 8 < width) {
        pp_text_font_set_locked(12);
        width = pp_text_width(message, -1);
    }
    count = nplayers;
    line = pp_text_line_height();
    for (i = 0; i < count; i++) {
        s32 port = (s32)(((u32)NAT_AT(players, i).car >> 16) & 0xFF);

        if ((gstate & 2097152) && walk_disable == 0 && NAT_AT(paks, port).rumble_pak == 0) {
            if (NAT_AT(rumble_box, i) == 0) {
                const HudNameSlot *at = &NAT_AT(hud_name_pos, count * 4 + i - 4);
                s32 half_w = width / 2;
                s32 half_h = line / 2;
                arr_80116DE4_t *box = pp_ui_box_create(at->x - half_w - 8, at->y - half_h - 4, half_w + at->x + 8, half_h + at->y + 4, 255, 0, i, 1);
                u32 color_a = NAT_AT(arr_80116198, i).unk_0;
                u32 color_b = NAT_AT(arr_80116198, i).unk_4;
                u8 first[4] = { (u8)(color_a >> 24), (u8)(color_a >> 16), (u8)(color_a >> 8), (u8)color_a };      /* the colours as the big-endian bytes of their words */
                u8 second[4] = { (u8)(color_b >> 24), (u8)(color_b >> 16), (u8)(color_b >> 8), (u8)color_b };

                NAT_AT(rumble_box, i) = nat_map_n64(box);
                pp_ui_box_text_pair_set(box, first, second);
                count = nplayers;
            }
        } else if (NAT_AT(rumble_box, i) != 0) {
            pp_ui_box_release((arr_80116DE4_t *)nat_map_host(NAT_AT(rumble_box, i)));
            NAT_AT(rumble_box, i) = 0;
            count = nplayers;
        }
    }
    result = 1;
    if (gstate & 4194304) {
        blt->anim_func = 0;
        if (blt->hide != 1) {
            blt->hide = 1;
            pp_UpdateBlit(blt);
        }
        result = 0;
    }
    return result;
}

PPRet pp_thunk_hud_rumble_insert_prompt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_rumble_insert_prompt((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_rumble_insert_prompt = { "hud_rumble_insert_prompt", 0x80106874u, "i", 'i', 32, pp_thunk_hud_rumble_insert_prompt, 'g' };
