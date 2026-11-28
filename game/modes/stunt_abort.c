/*
 * stunt_abort — ends a player's stunt combo early.
 *
 * Marks the player's stunt record as done and, if the combo has any tricks
 * (sequence count != 0), awards the landing type 11 to close it. Then it clears the
 * player's trick detector slice (stunt_tricks[idx]) and sets its
 * flags to 0x15000000. The file holds a private copy of stunt_award (ROM stunt_award).
 *
 * ROM: 0x800C3578 (148 bytes)  stunt_abort
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the private copy of stunt_award is stunt_award_apply (native/stunt.h); stunt_scores[idx] / stunt_tricks[idx] are the score and
 * detector records. The memset clears the whole native detector record. A player outside the four records is a fault (ARRAY_AT).
 */
#include "native/stunt.h"

void pp_stunt_abort(s32 idx);

void pp_stunt_abort(s32 idx)
{
    StuntScore *score = &ARRAY_AT(stunt_scores, idx);
    StuntTrick *tricks = &ARRAY_AT(stunt_tricks, idx);

    score->no_bonus = 1;
    if (score->count != 0) {
        stunt_award_apply(idx, 11);
    }
    memset(tricks, 0, sizeof *tricks);   /* the whole record, including its one unused word */
    tricks->flags = tricks->flags | 352321536;
}
