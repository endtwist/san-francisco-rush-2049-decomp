/* game/frontend/results_standings_stunt_draw.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x80101D84   size: 1176 bytes
 *   started from: nothing (no C source anywhere)
 *   what it is: the stunt-results table draw (docs/048: prints SR_TOTAL / SR_BEST with "%d").
 *     IPA function (saves no callee-saved register). Rows r = 0..D_80152744, columns c = 0..2;
 *     cell (0,0) is skipped. Pass 1 fills the cell boxes with results_cell_box_draw (IPA t1=x, t2=w,
 *     a2=RGBA bytes, t3=y, t4=h; C order x, w, colour, y, h): x = 70+60c, y = 36+14r, 60x14, colour by the row's player
 *     slot byte 0x80143F54[r-1] (0 blue, 1 red, 2 yellow, 3 green, alpha 0xC0; header cells
 *     plain black). Pass 2 prints the cells with state_utility(x = 100+60c, y = 43+14r, str):
 *     column 0 = player name (race_position_update copy of the player's name record, or the
 *     string at 0x80120344 for a row past the player count), header row = text table entries
 *     +0x208 / +0x354, other cells = sprintf("%d", best / total stunt points at 0x80152040 /
 *     0x8015204C + slot*120). Each print runs under the 0x801461D0 lock with slot_state_setup
 *     (IPA s2) 11 or 12; render_helper(0) / render_helper(-1) bracket the table.
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py results_standings_stunt_draw.
 * validated by the oracle (game/tests/oracle_ui/test.sh). */
#include "pp_rt.h"

void pp_results_standings_stunt_draw(void);

#define LOCK  0x801461D0u
#define SLOTS 0x80143F54u                   /* s8 player slot per results row */

static void slot_locked(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
}

void pp_results_standings_stunt_draw(void)
{
    PP_FRAME(fp, 0x188);
    u32 col = fp + 0x134, name = fp + 0x68, num = fp + 0x150;
    s32 nrows = pp_ld_s8(0x80152744u) + 1, ncols = 3, r, c;
    u32 s6 = pp_ld_u32(fp + 0x178);          /* the ROM keeps the string pointer in a frame slot */

    for (r = 0; r < nrows; r++)
        for (c = 0; c < ncols; c++) {
            if (r == 0 && c == 0)
                continue;
            pp_st_u8(col + 0, 0);
            pp_st_u8(col + 1, 0);
            pp_st_u8(col + 2, 0);
            pp_st_u8(col + 3, 0xC0);
            if (c > 0 && r > 0) {
                switch (pp_ld_s8(SLOTS + r - 1)) {
                case 0: pp_st_u8(col + 2, 0x80); break;
                case 1: pp_st_u8(col + 0, 0x80); break;
                case 2: pp_st_u8(col + 1, 0x80); pp_st_u8(col + 0, 0x80); break;
                case 3: pp_st_u8(col + 1, 0x80); break;
                default: break;
                }
            }
            /* argument order = the port's signature (x, w, colour, y, h; IPA t1, t2, a2, t3, t4:
             * tools/port2/world/data/argmaps.txt). The old order (x, y, w, h, colour) passed the width
             * as the colour pointer to the production port: stunt results faulted at 60+3 (batch 14). */
            pp_call_v(0x80100D5Cu, "iiiii", "results_cell_box_draw", 5, pp_ai((u32)(c * 60 + 70)), pp_ai(60), pp_ai(col),
                      pp_ai((u32)(r * 14 + 36)), pp_ai(14));
        }
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    slot_locked(11);
    for (r = 0; r < nrows; r++) {
        for (c = 0; c < ncols; c++) {
            if (r == 0 && c == 0)
                goto next;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 43), x = (s16)(c * 60 + 100);
                s32 slot;
                slot_locked(11);
                slot = pp_ld_s8(SLOTS + r - 1);
                if (slot < pp_ld_s16(0x8014A108u)) {
                    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(pp_ld_u32(0x801146ACu + (u32)slot * 4u)));
                    slot = pp_ld_s8(SLOTS + r - 1);
                    s6 = pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(slot * 76))) + 0x14;
                } else {
                    s6 = 0x80120344u;
                    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(4));
                }
                pp_call_v(0x800BE7BCu, "iii", "race_position_update", 3, pp_ai(name), pp_ai(s6), pp_ai(60));
                pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)x), pp_ai((u32)y), pp_ai(name));
                goto unlock;
            }
            if (r == 0) {
                slot_locked(12);
                if (c == 1) {
                    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
                    s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x208);
                } else if (c == 2) {
                    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
                    s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x354);
                }
            } else if (c == 1) {
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
                s6 = num;
                pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num), pp_ai(0x8012034Cu),
                          pp_ai(pp_ld_u32(0x8015204Cu + (u32)(pp_ld_s8(SLOTS + r - 1) * 120))));
            } else if (c == 2) {
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
                s6 = num;
                pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num), pp_ai(0x80120350u),
                          pp_ai(pp_ld_u32(0x80152040u + (u32)(pp_ld_s8(SLOTS + r - 1) * 120))));
            }
            if (c != 0)
                pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(c * 60 + 100)),
                          pp_ai((u32)(s32)(s16)(r * 14 + 43)), pp_ai(s6));
        unlock:
            slot_locked(11);
        next:;
        }
    }
    pp_st_u32(fp + 0x178, s6);
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_results_standings_stunt_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_standings_stunt_draw();
    return r;
}
const PPPortInfo pp_info_results_standings_stunt_draw = { "results_standings_stunt_draw", 0x80101D84u, "", 'v', 32, pp_thunk_results_standings_stunt_draw, 'o' };
