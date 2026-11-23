/*
 * results_sort — orders the players for the results screen.
 *
 * Starts the order table slots_80143F54_s1 as 0, 1, 2 and so on for the nplayers players. For game mode 4 it bubble-sorts the human players by the key at +20 of the 120-byte records at stunt_scores, largest first, and counts
 * ties with the leader (ROM: 0x80150B60 and the byte flags 0x80150B68 + i); mode 6 does the same with its own key; the other modes sort by race result.
 *
 * ROM: 0x800F7F3C (1396 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"

void pp_results_sort(void);

/* the sort key of a player: a function of the car slot the player drives */
typedef s32 (*SortKey)(s16 slot);

static s32 key_stunt_score(s16 slot) { return stunt_scores[nat_idx(slot, 4)].key; }
static s32 key_pl_3a3(s16 slot) { return game_car[nat_idx(slot, 6)].pl_3a3; }
static s32 key_team_kills(s16 slot) { return team_kills[nat_idx(team_table[nat_idx(slot, 20)], 4)].kills; }
static s32 key_place(s16 slot) { return game_car[nat_idx(slot, 6)].place_EE; }

/* the car slot of the player in position pos of the order table */
static s16 slot_at(s32 pos)
{
    return cars[nat_idx(slots_80143F54_s1[nat_idx(pos, 4)].player, 6)].slot_7C6;
}

/* bubble sort of the human players: a pair is swapped when the key says so (descending: the later one is larger) */
static void sort_humans(SortKey key, s32 descending)
{
    s32 i;
    s32 j;

    for (i = 0; i < num_humans - 1; i++) {
        for (j = 0; j < num_humans - 1; j++) {
            s8 a = slots_80143F54_s1[nat_idx(j, 4)].player;
            s8 b = slots_80143F54_s1[nat_idx(j + 1, 4)].player;
            s16 ia = cars[nat_idx(a, 6)].slot_7C6;
            s16 ib = cars[nat_idx(b, 6)].slot_7C6;
            s32 swap = descending ? key(ia) < key(ib) : key(ib) < key(ia);

            if (swap) {
                slots_80143F54_s1[nat_idx(j + 1, 4)].player = a;
                slots_80143F54_s1[nat_idx(j, 4)].player = b;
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
            unk_80150B60 = unk_80150B60 + 1;
            arr_80150B68[nat_idx(i, 8)] = 1;
        }
    }
}

void pp_results_sort(void)
{
    s32 i;

    for (i = 0; i < nplayers; i++) {
        slots_80143F54_s1[nat_idx(i, 4)].player = (s8)i;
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

PPRet pp_thunk_results_sort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_sort();
    return r;
}
const PPPortInfo pp_info_results_sort = { "results_sort", 0x800F7F3Cu, "", 'v', 32, pp_thunk_results_sort, 'g' };
