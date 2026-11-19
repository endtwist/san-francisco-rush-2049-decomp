/*
 * records_remove_owner — removes an id from the ranked lists at 0x80151690.
 *
 * The tables are 12 groups (stride 60) of three lists of five s32 ids, with
 * parallel f32 values at 0x80150F88 + 4 (group stride 96, list stride 20).
 * Every slot equal to the argument is removed: later slots of that list shift
 * up one place, the last slot gets value 0.0 and id -1, and the same position
 * is tested again. Nothing here concerns audio channels.
 *
 * ROM: 0x80094A54 (468 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_records_remove_owner(s32 handle);

/* Removes `id` from every ranked list: later entries move up one place, the last takes value 0.0 and id -1, and the same slot is
 * looked at again. */
void pp_records_remove_owner(s32 id)
{
    s32 group;
    s32 list;
    s32 slot;
    s32 index;
    for (group = 0; group < 12; group++) {
        for (list = 0; list < 3; list++) {
            s32 *ids = &rank_ids[group].id[list * 5];
            f32 *weights = &rank_weights[group].weight[list * 5];
            for (slot = 0; slot < 5; slot++) {
                if (id == ids[slot]) {
                    for (index = slot; index < 4; index++) {
                        weights[index] = weights[index + 1];
                        ids[index] = ids[index + 1];
                    }
                    weights[index] = 0.0f;
                    ids[index] = -1;
                    slot--;
                }
            }
        }
    }
}

PPRet pp_thunk_records_remove_owner(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_records_remove_owner((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_records_remove_owner = { "records_remove_owner", 0x80094A54u, "i", 'v', 32, pp_thunk_records_remove_owner, 'g' };
