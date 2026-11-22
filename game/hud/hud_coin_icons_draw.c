/*
 * hud_coin_icons_draw — draws the two spinning coin icons and their counts for each player.
 *
 * For each of the 0x80151AD0 players, two icons: the first time it creates a scene node for the icon model, then scales and spins it (angle
 * 0x80116178), places it at the player's HUD anchor and renders it. When the coin display is on (0x80146113) and the player is not
 * finished it shows the node and prints the coin count (player_coin_count) twice, shadow first, otherwise hides it. Text is drawn under the
 * 0x801461D0 lock with font 10 (one player) or 12.
 *
 * ROM: 0x800B7A40 (1464 bytes)
 * Native: the icons are hud_coin_icon[player * 2 + k] (the scene-node handle and the Xform the node is drawn with); the anchor of an icon is the entry
 * (players - 1) * 4 + player of coin_pos (battle_coin_pos in the battle mode, game mode 4); the camera record of a player is views[player]; the two
 * resource names are coin_icon_names (addresses of ROM strings, handed on to res_record_find_by_name); the screen point the original kept in
 * its frame (two halfwords at +0xFC) and the count text (+0xF4) are locals at their frame addresses (nat_frame_local).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "render/rdl_text.h"
void pp_text_color_set(s32 mode);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef scene_node_create
s32 scene_node_create(s32 id, u32 object, s16 parent, s32 flags);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
#undef mat3_rotate_y
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);
#undef mat3_scale
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);

s32 pp_hud_coin_icons_draw(s32 arg0);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

#define TEXT_FMT_COIN_COUNT 0x90        /* offset in hud_text of the coin count format */

/* the original's frame is 0x100 bytes: the screen point at +0xFC, the count text at +0xF4 */
#define FRAME_SIZE 0x100u
#define XY_OFF 0xFCu
#define TEXT_OFF 0xF4u

static const SpeedoSlot *anchor_of(s32 players, s32 p)
{
    s32 entry = (players - 1) * 4 + p;

    return game_mode == 4 ? &NAT_AT(battle_coin_pos, entry) : &NAT_AT(coin_pos, entry);
}
static s32 step_y(s32 n) { return n == 1 ? 15 : n == 2 ? 12 : 8; }

s32 pp_hud_coin_icons_draw(s32 arg0)
{
    s16 xy[2];
    u8 text[8];
    u32 xy_addr, text_addr;
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 p, k;

    (void)arg0;
    memset(xy, 0, sizeof xy);
    memset(text, 0, sizeof text);
    xy_addr = nat_frame_local(xy, sizeof xy, FRAME_SIZE, XY_OFF);
    text_addr = nat_frame_local(text, sizeof text, FRAME_SIZE, TEXT_OFF);
    pp_text_depth_set(0.0f);
    nat_text_lock_take();
    pp_text_font_set(nplayers == 1 ? 10 : 12);
    nat_text_lock_give();
    justify = 0;
    justify_v = 1;
    if (nplayers > 0) {
        f32 scale_default = hud_icons.scale_default, scale_split = hud_icons.scale_mode_1_2;

        for (p = 0; p < nplayers; p++) {
            const View *view = &NAT_AT(views, p);

            for (k = 0; k < 2; k++) {
                CoinIcon *icon = &NAT_AT(hud_coin_icon, p * 2 + k);
                f32 sc;
                const SpeedoSlot *slot;

                if (icon->handle == -1) {
                    s32 node = res_record_find_by_name(NAT_AT(coin_icon_names, k), 0, (s8)(lang.unk_0_0 - 1), 1);

                    node = scene_node_create((u32)node, nat_map_n64(&icon->xf), (u32)-1, 0);
                    icon->handle = (s16)node;
                    scene_node_hide((u32)(s32)icon->handle, 1, 15);
                    NAT_AT(models, icon->handle).scaleB = 10.0f;
                }
                sc = num_humans == 1 || num_humans == 2 ? scale_split : scale_default;
                mat3_scale((const f32 (*)[3])(view), (f32 (*)[3])(&icon->xf), sc);
                mat3_rotate_y(hud_icon_angle, (f32 (*)[3])(&icon->xf));
                slot = anchor_of(nplayers, p);
                xy[0] = (s16)(u16)slot->x;
                xy[1] = (s16)(u16)((u32)step_y(nplayers) * (u32)k + (u32)slot->y);
                view_screen_point_unproject(p, xy_addr, nat_map_n64(view), 2.0f, nat_map_n64(&icon->xf.pos_x));
                if (options.coin_display != 0 && game_car[p].place_locked_EF != 1) {
                    s32 x, y;

                    scene_node_show((u32)(s32)icon->handle, 0, arr_80114C48[p]);
                    slot = anchor_of(nplayers, p);
                    x = (s16)((nplayers == 1 ? 12 : 8) + slot->x);
                    y = (s16)((u32)step_y(nplayers) * (u32)k + (u32)slot->y);
                    const RdlArg count_args[] = { { 'i', { .i = (s32)player_coin_count(p, k + 1) } }, { 0, { .i = 0 } } };

                    pp_text_sprintf(text, &hud_text[TEXT_FMT_COIN_COUNT], count_args);
                    pp_text_color_set(0);
                    text_draw((s32)(s16)(x + 1), (s32)(s16)(y + 1), text_addr);
                    pp_text_color_set(1);
                    text_draw(x, y, text_addr);
                } else {
                    scene_node_hide((u32)(s32)icon->handle, 1, 15);
                }
            }
        }
        justify = 0;
    }
    justify_v = 3;
    pp_text_depth_set(-1.0f);
    nat_local_release(xy);
    nat_local_release(text);
    return 1;
}

PPRet pp_thunk_hud_coin_icons_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_coin_icons_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_coin_icons_draw = { "hud_coin_icons_draw", 0x800B7A40u, "i", 'i', 32, pp_thunk_hud_coin_icons_draw, 'o' };
