/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : game_results_update   ROM addr 0x800FEE04   size 1172 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              game_results_update); both candidates were empty stubs.
 *   what     : draws the race-settings summary panel: a title string (text table
 *              0x8017A4E4 +0xD0, centred), then four rows (0x801102B4 + i*0x40; a row
 *              is skipped while its slide-in value [+8] is between two ROM limits),
 *              each a label (string table 0x8017A4F0) and a value printed with
 *              fcvt_wrapper / func_800BE6A4 into a stack buffer and upper-cased.
 *              Text positions come from brake_light_update (5th arg = out x/y).
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_lock_setup(s32 v)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)v));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}
static void w2_pos(u32 a1, u32 out)
{
    pp_call_v(0x800A6244u, "iiiii", "brake_light_update", 5, pp_ai(0), pp_ai(a1), pp_ai(0x80150B70u), pp_ai(0), pp_ai(out));
}
static void w2_text(s32 x, s32 y, u32 s)
{
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(s));
}
static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)c)); }
static void w2_fade(f32 f) { pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(f)); }
static void w2_copy_tint(void)
{
    u32 a = pp_ld_u32(0x801146BCu), b = pp_ld_u32(0x801146C0u);
    pp_st_u32(0x80118E28u, a);
    pp_st_u32(0x80118E2Cu, b);
}

void pp_game_results_update(void);

/* game_results_update @ 0x800FEE04: hand decompiled (wave2/loop) */
void pp_game_results_update(void)
{
    PP_FRAME(_fp, 0xF0);
    const u32 out = _fp + 0xB8, buf = _fp + 0xBC;
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E24u, 1);
    pp_st_u32(0x80118E20u, 0);
    w2_lock_setup(0xD);
    w2_colour(1);
    w2_pos(0x801105A4u, out);
    s32 x = pp_ld_s16(out), y = pp_ld_s16(out + 2);
    u32 w = pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xD0)), pp_ai((u32)-1));
    w2_text(x - (s32)(w >> 1), y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xD0));
    w2_lock_setup(0xB);
    f32 l28 = pp_ld_f32(0x80124828u), l26 = pp_ld_f32(0x8012482Cu);
    f32 l24 = pp_ld_f32(0x80124830u), l22 = pp_ld_f32(0x80124834u);
    u32 row = 0x801102B4u;
    for (s32 i = 0; i < 4; i++, row += 0x40) {
        f32 v = pp_ld_f32(row + 8);
        if (l22 < v && v < l24) continue;
        if (l26 < v && v < l28) w2_fade(128.0f); else w2_fade(-1.0f);
        if (pp_ld_f32(row + 8) < pp_ld_f32(0x80124838u)) { w2_copy_tint(); w2_colour(1); }
        else { w2_copy_tint(); w2_colour(0x16); }
        w2_pos(row + 0x30, out);
        x = pp_ld_s16(out) - 0x37; y = pp_ld_s16(out + 2);
        u32 lab = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x4E) * 4 + (u32)i * 4);
        w2_text(x, y, lab);
        switch (i) {
        case 0:
            pp_call_v(0x800B4360u, "iii", "fcvt_wrapper", 3, pp_ai(buf), pp_ai(0x8011F6E0u), pp_ai((u32)(s32)pp_ld_s8(0x80146115u)));
            break;
        case 1:
            pp_call_v(0x800B4360u, "iii", "fcvt_wrapper", 3, pp_ai(buf), pp_ai(0x8011F6E4u), pp_ai((u32)(s32)pp_ld_s8(0x80146114u)));
            break;
        case 2: {
            s32 m = pp_ld_s32(0x80110640u);
            u32 s;
            if (m == 12) s = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x88);
            else if (m == 13) s = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x20) * 4);
            else s = pp_ld_u32(0x80110030u + (u32)(m * 4));
            pp_call_v(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai(buf), pp_ai(s));
            break;
        }
        default: {
            u32 s = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)((s32)pp_ld_s8(0x80146117u) * 4)
                              + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x50) * 4);
            pp_call_v(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai(buf), pp_ai(s));
            break;
        }
        }
        for (u32 p = buf; pp_ld_u8(p) != 0; p++) {
            u8 c = pp_ld_u8(p);
            pp_st_u8(p, (c >= 0x61 && c < 0x7B) ? (u8)(c ^ 0x20) : c);
        }
        w2_pos(row + 0x130, out);
        x = pp_ld_s16(out) - 0x23; y = pp_ld_s16(out + 2);
        w2_text(x, y, buf);
    }
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    w2_fade(-1.0f);
    w2_copy_tint();
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
}

PPRet pp_thunk_game_results_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_results_update();
    return r;
}
const PPPortInfo pp_info_game_results_update = { "game_results_update", 0x800FEE04u, "", 'v', 32, pp_thunk_game_results_update, 'o' };
