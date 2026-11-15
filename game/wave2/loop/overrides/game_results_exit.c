/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : game_results_exit   ROM addr 0x800FFDE8   size 1916 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              game_results_exit); the only candidate
 *              (work/game/race/game_results_exit/base.c) is an empty body.
 *   args     : the player index is NOT in $a0: the ROM reads it as a byte from the
 *              caller's outgoing-arg slot (lb 0x223($sp) after a 0x220 frame = low
 *              byte of the BE word at entry sp+0; tools/port2/loop/argmaps.txt
 *              `game_results_exit sp+0`). C parameter = that word; player = (s8).
 *   what     : per-player results overlay: name/position text (race_position_update
 *              + state_utility), then either the "continue" prompt
 *              (camera_auto_follow) or the 12-row split-time table (rows filtered by
 *              their f32 at +8, scaled x positions through brake_light_update).
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

#define W2_NP 0x80151AD0u
#define W2_G  0x8017A4E0u

static void w2_lock(s32 arg)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)arg));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}

static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)c)); }

static void w2_text(s32 x, s32 y, u32 str)
{
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(str));
}

static void w2_project(s32 player, u32 pos, u32 cam, u32 out)
{
    pp_call_v(0x800A6244u, "iiiii", "brake_light_update", 5, pp_ai((u32)player), pp_ai(pos), pp_ai(cam),
              pp_ai(0), pp_ai(out));
}

static u32 w2_string(u32 idx_off, u32 extra)
{
    u32 tab = pp_ld_u32(W2_G + 0x10);
    return pp_ld_u32(tab + (u32)pp_ld_u16(pp_ld_u32(W2_G + 0xC) + idx_off) * 4u + extra);
}

void pp_game_results_exit(s32 arg);

/* game_results_exit @ 0x800FFDE8: hand decompiled (wave2/loop) */
void pp_game_results_exit(s32 arg)
{
    PP_FRAME(_fp, 0xE8);
    const u32 buf = _fp + 0, out = _fp + 0xE0;
    s32 player = (s8)arg;
    f32 scale = pp_ld_f32(0x80112A9Cu);
    if (pp_ld_s16(W2_NP) >= 2) scale = scale * 0.5f;
    w2_lock(0xB);
    u32 rec = 0x8014A118u + (u32)(player * 76);
    pp_st_s32(0x80118E20u, 1);
    pp_st_s32(0x80118E24u, 1);
    if (pp_ld_u8(rec + 1) == 5) goto end;
    u32 flag = 0x8015418Cu + (u32)player;
    if (pp_ld_s8(flag) != 1 && (pp_ld_u32(0x801174B4u) & 0x7C0000u) == 0) goto end;
    {
        u32 car = 0x80111998u + (u32)(player * 1088);
        u32 cam = 0x80150B70u + (u32)(player * 152);
        w2_project(player, car + 0x370, cam, out);
        s32 x = pp_ld_s16(out), y = pp_ld_s16(out + 2);
        w2_lock(pp_ld_s16(W2_NP) >= 2 ? 0xB : 0xD);
        w2_colour(1);
        s32 width = pp_ld_s16(W2_NP) == 1 ? 0x96 : 0x45;
        u32 nm = pp_ld_u32(pp_ld_u32(rec + 0x48));
        pp_call_v(0x800BE7BCu, "iiii", "race_position_update", 4, pp_ai(buf), pp_ai(nm + 0x14),
                  pp_ai((u32)(s32)(s16)width), pp_ai(nm));
        w2_text(x, y, buf);
        pp_st_s32(0x80118E20u, 0);
        pp_st_s32(0x80118E24u, 1);
        if (pp_ld_s8(flag) == 0) {
            if ((pp_ld_u32(0x801174B4u) & 0x7C0000u) != 0) {
                w2_lock(pp_ld_s16(W2_NP) == 1 ? 0xA : 0xB);
                w2_colour(1);
                u32 b = 0x80113EE0u + (u32)((s32)pp_ld_s16(W2_NP) * 96) + (u32)((s32)(s8)arg * 24);
                pp_st_s32(0x80118E20u, 1);
                pp_st_s32(0x80118E24u, 1);
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7,
                          pp_ai((u32)(s32)pp_ld_s16(b - 0x4E)), pp_ai((u32)(s32)pp_ld_s16(b - 0x4A)),
                          pp_ai((u32)(s32)pp_ld_s16(b - 0x56)), pp_ai((u32)(s32)pp_ld_s16(b - 0x52)),
                          pp_ai((u32)-1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(W2_G + 4) + 0x98)));
                pp_st_s32(0x80118E24u, 3);
                pp_st_s32(0x80118E20u, 0);
            }
            goto end;
        }
        w2_lock(pp_ld_s16(W2_NP) == 1 ? 0xB : 0xC);
        const f32 lo = pp_ld_f32(0x80124840u), hi = pp_ld_f32(0x8012483Cu);
        u32 row = 0x80111998u + (u32)(player * 1088);
        for (s32 i = 0; i != 12; i++, row += 0x40) {
            f32 v = pp_ld_f32(row + 8);
            if (lo < v && v < hi) continue;
            u32 n = pp_ld_u8(row + 0x3C);
            if (n == 0) continue;
            pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af((f32)n));
            pp_call_v(0x800F6928u, "f", "func_800F6928", 1, pp_af(pp_ld_f32(row + 0x38) - 10.0f));
            w2_project((s8)arg, row + 0x30, cam, out);
            f32 k = i == 10 ? 35.0f : i == 11 ? 55.0f : 45.0f;
            f32 d = ((k * scale) * 300.0f) / pp_ld_f32(0x80112AB0u);
            x = pp_f2i_s32((f32)pp_ld_s16(out) - d);
            y = pp_ld_s16(out + 2);
            pp_st_u32(0x80118E28u, pp_ld_u32(0x801146BCu));
            pp_st_u32(0x80118E2Cu, pp_ld_u32(0x801146C0u));
            if (pp_ld_f32(row + 8) < pp_ld_f32(0x80124844u)) {
                w2_colour(1);
                u32 t = pp_ld_u8(rec + 1);
                if (pp_ld_s8(0x80144036u + t * 772u) == 0 && i == 10) w2_colour(3);
            } else {
                w2_colour(0x16);
            }
            w2_text(x, y, w2_string(0x26, (u32)(i * 4)));
            if (i == 10) {
                f32 d2 = (25.0f * scale) * 300.0f;
                w2_project((s8)arg, car + 0x330, cam, out);
                x = pp_f2i_s32((f32)pp_ld_s16(out) - d2 / pp_ld_f32(0x80112AB0u));
                u32 t = pp_ld_u8(rec + 1);
                s32 sel = pp_ld_s8(0x80144036u + t * 772u);
                y = pp_ld_s16(out + 2);
                u32 s;
                if (sel == 0) s = w2_string(0x20, 0);
                else s = w2_string(0x22, (u32)((s32)pp_ld_s8(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x2B) * 4));
                w2_text(x, y, s);
            }
        }
    }
end:
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
}

PPRet pp_thunk_game_results_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_results_exit((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_game_results_exit = { "game_results_exit", 0x800FFDE8u, "i", 'v', 32, pp_thunk_game_results_exit, 'o' };
