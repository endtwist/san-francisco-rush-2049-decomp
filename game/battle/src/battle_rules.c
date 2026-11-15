/* battle_rules.c — main-image battle scoring rules (docs/068 sec. 6): the
 * 4x4 kill/score matrix and the kill-credit gate. Same memory model as the
 * rest of gamecore/battle (bx_mem.h); validated by cases RULE_* (ROM vs C).
 * The o32 home-slot stores these ROM functions make into their caller's
 * argument area are not modelled: that area belongs to the callee by the
 * calling convention and no caller reads it back. */
#include "battle.h"

#define SCORE_MATRIX 0x80149428u   /* s8 [4][4]: [scorer][victim] */

/* ------------------------------------------------------------------------
 * 0x800F7E30, 64 B, hand. score[(s8)a][(s8)b] += c (byte add, wraps).
 * Callers: 0x8038D45C (apply_damage kill), 0x80391510 (hit event),
 * 0x80393820 (scoreboard). Validation: cases RULE_7E30_*.
 * ------------------------------------------------------------------------ */
void m_800F7E30_score_add(s32 a, s32 b, s32 c)
{
    u32 p = SCORE_MATRIX + (u32)((s8)a * 4 + (s8)b);
    WU8(p, (u32)(BS8(p) + c));
}

/* ------------------------------------------------------------------------
 * 0x800F7E70, 64 B, hand. Battle score reset: the 16-byte matrix and the
 * word 0x8015256C cleared (memset 0x80002790). Validation: RULE_7E70_*.
 * ------------------------------------------------------------------------ */
void m_800F7E70_score_reset(void)
{
    for (u32 i = 0; i < 16; i++) WU8(SCORE_MATRIX + i, 0);
    WU32(0x8015256Cu, 0);
}

/* ------------------------------------------------------------------------
 * 0x800C55E4, 96 B, hand. Kill credit (apply_damage 0x8038D45C on a kill:
 * (src car, dst car, 1)): only in gameplay mode 6 (battle) or 4 it forwards
 * the three s8 arguments to the hit event 0x803914B4. Validation:
 * RULE_C55E4_*.
 * ------------------------------------------------------------------------ */
void m_800C55E4_kill_credit(s32 a, s32 b, s32 c)
{
    u32 mode = BU32(0x8014A110u);
    if (mode == 6 || mode == 4) b_803914B4_hit_event((s8)a, (s8)b, (s8)c);
}
