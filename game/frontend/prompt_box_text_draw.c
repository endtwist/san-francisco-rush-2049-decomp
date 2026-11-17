/* game/frontend/prompt_box_text_draw.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800DD0C0   size: 908 bytes
 *   started from: nothing (no C source anywhere: not in src/, cloud/, work/, m2c/ghidra output)
 *   what it is: IPA helper of control_settings (its only caller). It saves no callee-saved
 *     register and takes its two parameters from its CALLER's argument home slots
 *     (0x1B8/0x1BC(sp) = caller sp+0 / sp+4; ROM-callee map "sp+0,sp+4"): row = p0, col = p1
 *     select a 44-byte rectangle record at 0x80153FD8 + p0*88 + p1*44 (s16 x@0x18 y@0x1A
 *     w@0x1C h@0x1E, s8 flag@1). It copies a string (text_strcpy / text_strcat) into a
 *     256-byte frame buffer, draws it with camera_auto_follow, and (when the mode word
 *     0x801174B4 has none of the bits 0x7C03FFFE set) draws two more lines through
 *     state_utility; slot_state_setup (IPA s2) brackets each draw under the 0x801461D0 lock.
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py prompt_box_text_draw.
 * validated by the oracle (game/tests/oracle_ui/test.sh). */
#include "pp_rt.h"

void pp_prompt_box_text_draw(s32 row, s32 col);

#define LOCK 0x801461D0u
#define UI   0x8017A4E0u                  /* fp: UI context (text table pointers at +4/+0xC/+0x10) */

static void slot_locked(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
}

void pp_prompt_box_text_draw(s32 row, s32 col)
{
    PP_FRAME(fp, 0x1B8);
    u32 buf = fp + 0xAC;
    s32 wide = (pp_ld_u32(0x801174B4u) & 0x7C03FFFEu) == 0;
    s32 v1, s4, a2, x, y, h;
    u32 r;

    slot_locked(11);
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    pp_call_v(0x800BE6A4u, "ii", "text_strcpy", 2, pp_ai(buf), pp_ai(pp_ld_u32(pp_ld_u32(UI + 4) + 0x1A0)));
    pp_call_v(0x800BE4F0u, "ii", "text_strcat", 2, pp_ai(buf),
              pp_ai(pp_ld_u32(pp_ld_u32(UI + 4) + (wide ? 0x19C : 0x198))));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    v1 = wide ? 40 : 20;
    s4 = wide ? 40 : 20;
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    a2 = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E);
    x = (s16)(a2 / 2 + pp_ld_s16(r + 0x18));
    y = (s16)((h - v1) / 2 + pp_ld_s16(r + 0x1A) + 20);
    pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)a2),
              pp_ai((u32)(s32)(s16)(h - s4)), pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    if (wide) {
        s32 n = (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
        s32 cx = pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18);
        s32 base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
        s32 flag;
        flag = pp_ld_s8(r + 1);
        slot_locked(flag ? 11 : 10);
        flag = pp_ld_s8(r + 1);
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(flag ? 1 : 0x16));
        flag = pp_ld_s8(r + 1);
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)cx),
                  pp_ai((u32)(s32)(s16)(base - (flag ? 0 : 1) + n)), pp_ai(pp_ld_u32(pp_ld_u32(UI + 4) + 0x3B0)));
        flag = pp_ld_s8(r + 1);
        slot_locked(flag ? 10 : 11);
        flag = pp_ld_s8(r + 1);
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(flag ? 0x16 : 1));
        flag = pp_ld_s8(r + 1);
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)cx),
                  pp_ai((u32)(s32)(s16)(base - (flag ? 1 : 0))),
                  pp_ai(pp_ld_u32(pp_ld_u32(UI + 0x10) + pp_ld_u16(pp_ld_u32(UI + 0xC) + 0x32) * 4u)));
    }
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    slot_locked(11);
}

PPRet pp_thunk_prompt_box_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_text_draw((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_text_draw = { "prompt_box_text_draw", 0x800DD0C0u, "ii", 'v', 32, pp_thunk_prompt_box_text_draw, 'o' };
