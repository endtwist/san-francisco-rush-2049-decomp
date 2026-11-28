/*
 * records_merge_player — merges a player's saved best times into the global records.
 *
 * Takes a player's profile handle and returns at once if its profile data is missing. For each of 12 tracks and 3 classes, the
 * profile's five saved times (big-endian floats of the profile's track rows) are inserted in order into the global top-5 times
 * (rank_weights[track].weight); a nonzero time goes in ahead of the first slot that is empty or slower, later slots shift down, and
 * rank_ids receives the profile handle as the owner of each inserted time.
 *
 * ROM: 0x800C734C (556 bytes)
 */
#include "native/types.h"
#include "native/rank_id.h"
#include "native/array_idx.h"
#include "native/loaders/nl_core.h"

void pp_records_merge_player(const ProfileRef *handle)
{
    const ProfileBlock *data;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 m;
    if (handle->slot->next == NULL) {
        return;
    }
    data = handle->slot->next->data;
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 3; j++) {
            const u8 *src = &data->prog_a[96u * (u32)ARRAY_IDX(i, 12) + 4u + 20u * (u32)ARRAY_IDX(j, 3)];
            f32 *times = &rank_weights[i].weight[5 * j];
            IndexUnion *own = &rank_ids[i].id[5 * j];
            l = 0;
            for (k = 0; k < 5; k++) {
                (void)ARRAY_IDX(k, 5);
                if (0.0f < nl_bef32(src + 4 * ARRAY_IDX(l, 5))) {
                    if (0.0f == times[k] || nl_bef32(src + 4 * l) < times[k]) {
                        for (m = 4; m > k; m--) {
                            times[m] = times[m - 1];
                            own[m] = own[m - 1];
                        }
                        times[k] = nl_bef32(src + 4 * l);
                        own[k] = rank_id_owner((void *)handle);
                        l++;
                    }
                }
            }
        }
    }
}
