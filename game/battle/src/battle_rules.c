/*
 * battle_rules — battle scoring rules: the 4x4 kill matrix and the kill-credit gate.
 *
 * battle_score_add adds c to the byte score_grid[scorer * 4 + victim] of the 4x4 matrix (the byte wraps). battle_kill_credit forwards its three s8 arguments to
 * the hit event only in game mode 6 (battle) or 4.
 *
 * ROM: 0x800F7E30 (64 bytes)  battle_score_add
 * ROM: 0x800C55E4 (96 bytes)  battle_kill_credit
 *
 * Native: the matrix is score_grid (s8 [scorer][victim]) of native/types.h.
 */
#include "battle.h"

/* score[(s8)a][(s8)b] += c (byte add, wraps). Callers: the damage on a kill, the hit event, the scoreboard. */
void battle_score_add(s32 a, s32 b, s32 c)
{
    s8 *cell = &ARRAY_AT(score_grid, (s8)a * 4 + (s8)b);

    *cell = (s8)(*cell + c);
}

/* Kill credit (the damage on a kill: source car, target car, 1): only in game mode 6 (battle) or 4 it forwards the three s8 arguments to the hit event. */
void battle_kill_credit(s32 a, s32 b, s32 c)
{
    u32 mode = (u32)game_mode;

    if (mode == 6 || mode == 4)
        battle_hit_event((s8)a, (s8)b, (s8)c);
}
