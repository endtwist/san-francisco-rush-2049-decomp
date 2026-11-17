/* wave-2 hand port (game/battle).
 *   function : battle_round_text_draw   ROM addr : 0x8010B5D0   size: 556 bytes
 *   source   : hand-decompiled from the ROM disassembly (the registered-heads seed
 *              cloud/work/registered-heads/seeds/battle_round_text_draw/group.c does not parse).
 * Battle-mode HUD task handler (descriptor at 0x801172C4; arg = the task record):
 * a pending pad-config flag (+0x1A) is consumed first (Input_ApplyPadConfig) and,
 * if still set, the frame is skipped. Otherwise, under the 0x801461D0 queue lock with
 * slot 13, formats the round/score line into a stack buffer (fcvt_wrapper with format
 * 0x801210CC or 0x801210E0, or a fixed string table entry for states 7/8, empty for
 * state 6), selects its colour (dispatch_handler) and draws it centred on the anchor
 * at 0x80117280 (object_manager_update = text width). Returns 1. */
#include "pp_rt.h"

s32 pp_battle_round_text_draw(u32 rec)
{
    PP_FRAME(fp, 0x98);
    if (pp_ld_s8(rec + 0x1A) != 0) {
        pp_st_s8(rec + 0x1A, 0);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(rec));
        if (pp_ld_s8(rec + 0x1A) != 0)
            return 1;
    }
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_st_u32(fp + 0x44, pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13)));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    s32 x = pp_ld_s16(0x80117280u), y = pp_ld_s16(0x80117282u);
    u32 buf = fp + 0x60, str = buf;
    pp_st_u32(fp + 0x88, buf);
    pp_st_u32(fp + 0x90, (u32)x);
    pp_st_u32(fp + 0x8C, (u32)y);
    if (pp_ld_s8(0x80117350u) != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x801210CCu),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A4)));
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    } else {
        s32 st = pp_ld_s32(0x801170FCu);
        if (st == 7 || st == 8) {
            u32 idx = pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x70);
            str = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + idx * 4u + (u32)st * 4u);
            pp_st_u32(fp + 0x88, str);
            pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
        } else if (st == 6) {
            pp_st_u8(buf, 0);
        } else {
            u32 t = pp_ld_u32(0x8015698Cu);
            u32 rp = pp_ld_u32(0x8014A160u + t * 76u);
            u32 idx = pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x70);
            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x801210E0u),
                      pp_ai(pp_ld_u32(rp) + 0x14), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4F0u) + idx * 4u)));
            pp_call_v(0x800B74A0u, "i", "text_color_set", 1,
                      pp_ai(pp_ld_u32(0x801146ACu + pp_ld_u32(0x8015698Cu) * 4u)));
        }
    }
    u32 w = pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(str), pp_ai((u32)-1));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)((u32)x - (w >> 1))),
              pp_ai((u32)y), pp_ai(str));
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_battle_round_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_battle_round_text_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_battle_round_text_draw = { "battle_round_text_draw", 0x8010B5D0u, "i", 'i', 32, pp_thunk_battle_round_text_draw, 'o' };
