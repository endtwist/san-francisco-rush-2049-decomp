/*
 * hud_coin_icons_draw — draws the two spinning coin icons and their counts for each player.
 *
 * For each of the 0x80151AD0 players, two icons: the first time it creates a scene node for the icon model, then scales and spins it (angle
 * 0x80116178), places it at the player's HUD anchor and renders it. When the coin display is on (0x80146113) and the player is not
 * finished it shows the node and prints the coin count (player_coin_count) twice, shadow first, otherwise hides it. Text is drawn under the
 * 0x801461D0 lock with font 10 (one player) or 12.
 *
 * ROM: 0x800B7A40 (1464 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

#define NPLAYERS 0x80151AD0u

static u32 anchor_base(void)
{
    return pp_ld_s32(0x8014A110u) == 4 ? 0x80394050u : 0x80115E28u;
}
static s32 step_y(s32 n) { return n == 1 ? 15 : n == 2 ? 12 : 8; }

s32 pp_hud_coin_icons_draw(s32 arg0)
{
    PP_FRAME(fp, 0x100);
    (void)arg0;
    text_depth_set(0.0f);
    s32 n0 = pp_ld_s16(NPLAYERS);
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(n0 == 1 ? 10 : 12);
    rom_osSendMesg(0x801461D0u, 0, 0);
    pp_st_u32(0x80118E20u, 0);
    pp_st_u32(0x80118E24u, 1);
    if (pp_ld_s16(NPLAYERS) > 0) {
        f32 f26 = pp_ld_f32(0x80123DD8u), f20 = pp_ld_f32(0x80123DDCu);
        s32 p = 0;
        do {
            u32 icons = 0x801541A8u + (u32)p * 104u;
            u32 sp6c = 0x80150B70u + (u32)p * 152u;   /* camera record, stride 0x98 (ROM 0x800B7B5C..7B88: ((p*5)*4 - p)*8) */
            s32 k = 0;
            do {
                u32 s0p = icons + (u32)k * 52u;
                if (pp_ld_s16(s0p) == -1) {
                    pp_st_u32(fp + 0xE8, pp_ld_u32(0x801161BCu));
                    pp_st_u32(fp + 0xEC, pp_ld_u32(0x801161C0u));
                    s32 a2 = (s8)(pp_ld_u8(0x80140BDCu) - 1);
                    u32 v = res_record_find_by_name(pp_ld_u32(fp + 0xE8 + (u32)k * 4u), 0, a2, 1);
                    v = scene_node_create(v, s0p + 4, -1, 0);
                    pp_st_u16(s0p, (u16)v);
                    scene_node_hide((s32)pp_ld_s16(s0p), 1, 15);
                    pp_st_f32(0x8012E710u + (u32)(s32)pp_ld_s16(s0p) * 68u, 10.0f);
                }
                s32 m = pp_ld_s16(0x8014A108u);
                f32 sc = m == 1 || m == 2 ? f20 : f26;
                mat3_scale(sp6c, s0p + 4, sc);
                mat3_rotate_y(pp_ld_f32(0x80116178u), s0p + 4);
                {
                    u32 base = anchor_base();
                    s32 n = pp_ld_s16(NPLAYERS);
                    u32 a0 = (u32)(n << 5) + (u32)p * 8u + base;
                    pp_st_u16(fp + 0xFC, (u16)pp_ld_u32(a0 - 0x20));
                    pp_st_u16(fp + 0xFE, (u16)((u32)step_y(n) * (u32)k + pp_ld_u32(a0 - 0x1C)));
                }
                view_screen_point_unproject(p, fp + 0xFC, sp6c, 2.0f, s0p + 0x28);
                if (pp_ld_s8(0x80146113u) != 0 && pp_ld_s8(0x80152907u + (u32)p * 952u) != 1) {
                    scene_node_show((s32)pp_ld_s16(s0p), 0, pp_ld_u32(0x80114C48u + (u32)p * 4u));
                    u32 base = anchor_base();
                    s32 n = pp_ld_s16(NPLAYERS);
                    u32 a0 = (u32)(n << 5) + (u32)p * 8u + base;
                    s32 x = (s16)((n == 1 ? 12 : 8) + pp_ld_s32(a0 - 0x20));
                    s32 y = (s16)((u32)step_y(n) * (u32)k + pp_ld_u32(a0 - 0x1C));
                    s32 k1 = k + 1;
                    u32 cnt = player_coin_count(p, k1);
                    pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(fp + 0xF4), pp_ai(0x80120E2Cu), pp_ai(cnt));
                    text_color_set(0);
                    text_draw((s32)(s16)(x + 1), (s32)(s16)(y + 1), fp + 0xF4);
                    text_color_set(1);
                    text_draw(x, y, fp + 0xF4);
                    k = (s16)k1;
                } else {
                    scene_node_hide((s32)pp_ld_s16(s0p), 1, 15);
                    k = (s16)(k + 1);
                }
            } while (k < 2);
            p = (s16)(p + 1);
        } while (p < pp_ld_s16(NPLAYERS));
        pp_st_u32(0x80118E20u, 0);
    }
    pp_st_u32(0x80118E24u, 3);
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_hud_coin_icons_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_coin_icons_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_coin_icons_draw = { "hud_coin_icons_draw", 0x800B7A40u, "i", 'i', 32, pp_thunk_hud_coin_icons_draw, 'o' };
