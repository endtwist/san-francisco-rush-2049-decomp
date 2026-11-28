/*
 * results_sort — orders the players for the results screen.
 *
 * Starts the order table finish_order as 0, 1, 2 and so on for the nplayers players. For game mode 4 it bubble-sorts the human players by their stunt
 * score (stunt_scores), largest first, and counts the ties with the leader (winner_tie_count, tied_with_winner); mode 6 does the same with its own key
 * and then by team kills; the other modes sort by race place.
 *
 * ROM: 0x800F7F3C (1396 bytes)
 */
#include "native/types.h"
#include "native/array_idx.h"

/* the sort key of a player: a function of the car slot the player drives */
typedef s32 (*SortKey)(s16 slot);

static s32 key_stunt_score(s16 slot) { return stunt_scores[array_idx(slot, 4)].key; }
static s32 key_pl_3a3(s16 slot) { return game_car[array_idx(slot, 6)].pl_kills; }
static s32 key_team_kills(s16 slot) { return team_kills[array_idx(team_table[array_idx(slot, 20)], 4)].kills; }
static s32 key_place(s16 slot) { return game_car[array_idx(slot, 6)].place; }

/* the car slot of the player in position pos of the order table */
static s16 slot_at(s32 pos)
{
    return cars[array_idx(finish_order[array_idx(pos, 4)].player, 6)].slot;
}

/* bubble sort of the human players: a pair is swapped when the key says so (descending: the later one is larger) */
static void sort_humans(SortKey key, s32 descending)
{
    s32 i;
    s32 j;

    for (i = 0; i < num_humans - 1; i++) {
        for (j = 0; j < num_humans - 1; j++) {
            s8 a = finish_order[array_idx(j, 4)].player;
            s8 b = finish_order[array_idx(j + 1, 4)].player;
            s16 ia = cars[array_idx(a, 6)].slot;
            s16 ib = cars[array_idx(b, 6)].slot;
            s32 swap = descending ? key(ia) < key(ib) : key(ib) < key(ia);

            if (swap) {
                finish_order[array_idx(j + 1, 4)].player = a;
                finish_order[array_idx(j, 4)].player = b;
            }
        }
    }
}

/* counts the players that tie with the leader and flags them */
static void mark_ties(SortKey key)
{
    s32 i;

    for (i = 1; i < num_humans; i++) {
        s16 f = slot_at(0);
        s16 c = slot_at(i);

        if (key(f) == key(c)) {
            winner_tie_count = winner_tie_count + 1;
            tied_with_winner[array_idx(i, 8)] = 1;
        }
    }
}

void pp_results_sort(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++) {
        finish_order[array_idx(i, 4)].player = (s8)i;
    }
    if (game_mode == 4) {
        sort_humans(key_stunt_score, 1);
        mark_ties(key_stunt_score);
    } else if (game_mode == 6) {
        sort_humans(key_pl_3a3, 1);
        sort_humans(key_team_kills, 1);
        mark_ties(key_pl_3a3);
    } else {
        sort_humans(key_place, 0);
        mark_ties(key_place);
    }
}
