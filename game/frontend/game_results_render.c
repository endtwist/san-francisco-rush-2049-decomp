/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : game_results_render   ROM addr : 0x800FF298   size: 1164 bytes
 *   source   : hand-decompiled from the ROM disassembly (the work/game/race attempt
 *              differs on every real state). The inventory name is a guess: this is the
 *              4-row race-setup options page (descriptor 0x801105DC).
 * Task handler (arg = task record, passed on to game_results_update in state 1;
 * returns 1). Title: "CONTROLLER %d %s" (pad-config mode, flag 0x7C0000 of 0x801174B4
 * and 0x8011064C) or string +0xD0, centred at y 10. Then 4 rows (selected row
 * 0x80110638 highlighted with colour 0x16): right-aligned label at x 0x8011065C-5
 * and the value at +5, upper-cased: laps / opponents ("%d" of 0x80146115 / 0x80146114),
 * the setting named by 0x80110640 (12 and 13 special strings) and the 0x80146117
 * choice. Ends with func_800ED66C(-1) and copies 0x801146BC/C0 to 0x80118E28/2C. */
#include "pp_rt.h"

#define LOCK()   pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1))
#define UNLOCK() pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0))
#define SLOT(k)  pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(k))
#define COLOR(c) pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(c))
#define DRAW(x, y, s) pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)(x)), \
                                pp_ai((u32)(s32)(s16)(y)), pp_ai(s))
static u32 width(u32 s) { return pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(s), pp_ai((u32)-1)); }
static u32 str(u32 off) { return pp_ld_u32(pp_ld_u32(0x8017A4E4u) + off); }
static u32 tbl(u32 idxoff) { return pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + idxoff) * 4u; }
static s32 lineh(void) { return (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0); }

s32 pp_game_results_render(u32 arg0)
{
    PP_FRAME(fp, 0x120);
    if (pp_ld_s32(0x801105B4u) == 1) {
        pp_call_v(0x800FEE04u, "i", "game_results_update", 1, pp_ai(arg0));
        return 1;
    }
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    LOCK(); SLOT(13); UNLOCK();
    COLOR(1);
    u32 buf = fp + 0xEC;
    if ((pp_ld_u32(0x801174B4u) & 0x7C0000u) && pp_ld_s8(0x8011064Cu) != 0) {
        pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(buf), pp_ai(0x8011F6C4u),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(str(0x3A4)));
        DRAW(0xA0 - (width(buf) >> 1), 10, buf);
    } else {
        u32 w = width(str(0xD0));
        DRAW(0xA0 - (w >> 1), 10, str(0xD0));
    }
    s32 y = lineh() * 2 + 10;
    LOCK(); SLOT(10); UNLOCK();
    s32 cx = pp_ld_s32(0x8011065Cu);
    pp_st_s32(fp + 0x118, cx);
    u32 s6 = 0x80146108u;
    for (s32 row = 0; row != 4; row++) {
        s32 xv = (s16)(cx + 5), xl = (s16)(cx - 5);
        COLOR(row == pp_ld_s32(0x80110638u) ? 0x16 : 1);
        u32 w = width(pp_ld_u32(tbl(0x4E) + (u32)row * 4u));
        s32 yy = (s16)y;
        DRAW((u32)xl - w, yy, pp_ld_u32(tbl(0x4E) + (u32)row * 4u));
        switch (row) {
        case 0:
            pp_call_v(0x800B4360u, "iii", "fcvt_wrapper", 3, pp_ai(buf), pp_ai(0x8011F6D8u), pp_ai((u32)(s32)pp_ld_s8(s6 + 0xD)));
            break;
        case 1:
            pp_call_v(0x800B4360u, "iii", "fcvt_wrapper", 3, pp_ai(buf), pp_ai(0x8011F6DCu), pp_ai((u32)(s32)pp_ld_s8(s6 + 0xC)));
            break;
        case 2: {
            s32 v = pp_ld_s32(0x80110640u);
            u32 s;
            if (v == 12)      s = str(0x88);
            else if (v == 13) s = pp_ld_u32(tbl(0x20));
            else              s = pp_ld_u32(0x80110030u + (u32)v * 4u);
            pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai(buf), pp_ai(s));
            break;
        }
        default: {
            s32 k = pp_ld_s8(s6 + 0xF);
            u32 s = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)k * 4u + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x50) * 4u);
            pp_call_i(0x800BE6A4u, "ii", "func_800BE6A4", 2, pp_ai(buf), pp_ai(s));
            break;
        }
        }
        if (pp_ld_u8(buf) != 0) {
            for (u32 p = buf; ; p++) {
                u8 ch = pp_ld_u8(p);
                if (ch == 0)
                    break;
                pp_st_u8(p, (ch >= 0x61 && ch < 0x7B) ? (u8)(ch ^ 0x20) : ch);
            }
        }
        DRAW(xv, yy, buf);
        y += lineh();
    }
    pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    u32 a = pp_ld_u32(0x801146BCu), b = pp_ld_u32(0x801146C0u);
    pp_st_u32(0x80118E28u, a);
    pp_st_u32(0x80118E2Cu, b);
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_game_results_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_game_results_render((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_game_results_render = { "game_results_render", 0x800FF298u, "i", 'i', 32, pp_thunk_game_results_render, 'o' };
