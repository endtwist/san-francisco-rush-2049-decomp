/*
 * stunt_abort — ends a player's stunt combo early.
 *
 * Marks the player's stunt record as done (+2 = 1) and, if the combo has any tricks
 * (sequence count != 0), awards the landing type 11 to close it. Then it clears the
 * player's trick detector slice (124 bytes at 0x801569B8 + idx * 124) and sets its
 * flags to 0x15000000. The file holds a private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C3578 (148 bytes)  stunt_abort
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the private copy of stunt_award is nat_stunt_award (native/nat_stunt.h); stunt_scores[idx] / stunt_tricks[idx] are the score and
 * detector records. The memset of the detector record is the callee the original calls through the registry; it still takes the N64 address
 * of the record (nat_map_n64) until that callee is converted. A player outside the four records is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"
#include "rom_calls.h"

void pp_stunt_abort(s32 idx);

/* stunt_abort @ 0x800C3578 */
void pp_stunt_abort(s32 idx)
{
    StuntScore *score = &NAT_AT(stunt_scores, idx);
    StuntTrick *tricks = &NAT_AT(stunt_tricks, idx);

    score->no_bonus = 1;
    if (score->count != 0) {
        nat_stunt_award(idx, 11);
    }
    memset(tricks, 0, sizeof *tricks);   /* the 124 bytes of the N64 record: the native record has no member in its one unused word */
    tricks->flags_0 = tricks->flags_0 | 352321536;
}

PPRet pp_thunk_stunt_abort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_stunt_abort((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_abort = { "stunt_abort", 0x800C3578u, "i", 'v', 32, pp_thunk_stunt_abort, 'g' };
