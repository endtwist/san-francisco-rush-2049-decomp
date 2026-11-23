/*
 * records_merge_player — merges a player's saved best times into the global records.
 *
 * Takes a player entry and returns at once if its profile data is missing. For
 * each of 12 tracks and 3 classes, the profile's five saved times (floats at
 * data +140 + track * 96 + 4 + class * 20) are inserted in order into the global
 * top-5 times at 0x80150F88 (same layout); a nonzero time goes in ahead of the
 * first slot that is empty or slower, later slots shift down, and the owner table
 * at 0x80151690 (60 bytes per track, 20 per class) receives the entry pointer
 * for each inserted time.
 *
 * ROM: 0x800C734C (556 bytes)
 *
 * Native: the handle is a ProfileRef (profile slot -> data cell -> the note block); the saved times are the track rows of the note's prog_a
 * (big-endian floats, 96 bytes a track), the best times are rank_weights[].weight and the owners rank_ids[].id.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/loaders/nl_core.h"
#include "save/records_rows.h"

void pp_records_merge_player(const ProfileRef *handle);

/* records_merge_player @ 0x800C734C */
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
            const u8 *src = &data->prog_a[96u * (u32)NAT_IDX(i, 12) + 4u + 20u * (u32)NAT_IDX(j, 3)];
            f32 *times = &rank_weights[i].weight[5 * j];
            s32 *own = &rank_ids[i].id[5 * j];
            l = 0;
            for (k = 0; k < 5; k++) {
                (void)NAT_IDX(k, 5);
                if (0.0f < nl_bef32(src + 4 * NAT_IDX(l, 5))) {
                    if (0.0f == times[k] || nl_bef32(src + 4 * l) < times[k]) {
                        for (m = 4; m > k; m--) {
                            times[m] = times[m - 1];
                            own[m] = own[m - 1];
                        }
                        times[k] = nl_bef32(src + 4 * l);
                        own[k] = (s32)nat_map_n64(handle);      /* rank_ids holds the handle word of the player */
                        l++;
                    }
                }
            }
        }
    }
}

PPRet pp_thunk_records_merge_player(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_records_merge_player((const ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_records_merge_player = { "records_merge_player", 0x800C734Cu, "i", 'v', 32, pp_thunk_records_merge_player, 'g' };
