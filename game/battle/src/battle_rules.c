/*
 * battle_rules — battle scoring rules: the 4x4 kill matrix and the kill-credit gate.
 *
 * m_800F7E30_score_add adds c to the byte score[scorer][victim] of the 4x4 matrix at
 * 0x80149428 (the byte wraps). m_800C55E4_kill_credit forwards its three s8 arguments to
 * the hit event b_803914B4 only in game mode 6 (battle) or 4. The o32 home-slot stores
 * the ROM makes into the caller's argument area are not modelled.
 *
 * ROM: 0x800F7E30 (64 bytes)  m_800F7E30_score_add
 * ROM: 0x800C55E4 (96 bytes)  m_800C55E4_kill_credit
 */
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
