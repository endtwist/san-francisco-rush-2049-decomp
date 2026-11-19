/*
 * stunt_award — scores one stunt trick for a player.
 *
 * Arguments: player, trick type (code) and a third value that the original only used as scratch. Marks the
 * player's record active, stamps the time and counts the trick in the combo; each new
 * type after the first raises the multiplier. It adds the trick's points (5 for types 0
 * to 4, 7, 8 and 9, 3 for types 5 and 6, 0 for type 11). Type 11 (land) closes the
 * combo: it adds the PERFECT or wing bonus and the combo-size bonus (3 or more
 * different types), multiplies the points by the multiplier when it is at least 2,
 * adds them to the total and the best stunt, copies the combo into the "last" fields
 * and clears the counters and the player's trick detector slice (flags set to
 * 0x15000000).
 *
 * ROM: 0x800C1B60 (1188 bytes)
 * Native: the body is nat_stunt_award (native/nat_stunt.h, shared with the converted detector files and stunt_abort): stunt_scores[idx] is the
 * score record, stunt_tricks[idx] the detector record that type 11 clears. The third argument is not used. A player outside the four records, or
 * a type outside 0..9 and 11 (the original read an uninitialised slot for 10 and indexed past its tables for the rest), is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_award(s32 idx, s32 code, s32 hits);

/* stunt_award @ 0x800C1B60 */
void pp_stunt_award(s32 idx, s32 code, s32 hits)
{
    (void)hits;
    nat_stunt_award(idx, code);
}

PPRet pp_thunk_stunt_award(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_stunt_award((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_award = { "stunt_award", 0x800C1B60u, "iii", 'v', 32, pp_thunk_stunt_award, 'g' };
