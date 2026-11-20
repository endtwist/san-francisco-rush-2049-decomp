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
 * Native: the entry, its owner and its save slot are handle records the model does not type, and the best-times table and the owner
 * table are cut across unrelated blocks of it. The function takes the handle chain and the two tables as the typed shapes of
 * records_rows.h (the entry shape carries its own handle, which is what the owner table stores; the registry thunk builds the shapes
 * from the image and writes the changed bytes back; the caller passes the real records once the model has them).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "save/records_rows.h"

typedef struct SaveSlot { const StatsTables *data; } SaveSlot;
typedef struct SaveOwner { const SaveSlot *slot; } SaveOwner;
typedef struct SaveEntry { const SaveOwner *owner; u32 handle; } SaveEntry;

void records_merge_player(const SaveEntry *entry, StatsTables *best, RecordOwners *owners);

/* records_merge_player @ 0x800C734C */
void records_merge_player(const SaveEntry *entry, StatsTables *best, RecordOwners *owners)
{
    const StatsTables *data;
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 l;
    if (entry->owner->slot == NULL) {
        return;
    }
    data = entry->owner->slot->data;
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 3; j++) {
            const f32 *src = data->a[NAT_IDX(i, 12)].times[NAT_IDX(j, 3)];
            f32 *times = best->a[i].times[NAT_IDX(j, 3)];
            u32 *own = owners->entry[i][NAT_IDX(j, 3)];
            l = 0;
            for (k = 0; k < 5; k++) {
                (void)NAT_IDX(k, 5);
                if (0.0f < src[NAT_IDX(l, 5)]) {
                    if (0.0f == times[NAT_IDX(k, 5)] || src[l] < times[k]) {
                        for (m = 4; m > k; m--) {
                            times[NAT_IDX(m, 5)] = times[NAT_IDX(m - 1, 5)];
                            own[NAT_IDX(m, 5)] = own[NAT_IDX(m - 1, 5)];
                        }
                        times[k] = src[l];
                        own[NAT_IDX(m, 5)] = entry->handle;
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
    u32 owner = nat_peek_u32(a[0].v.i);
    u32 slot = owner ? nat_peek_u32(owner + 44u) : 0;
    u32 data = slot ? nat_peek_u32(slot) : 0;
    SaveSlot sl; SaveOwner ow; SaveEntry en;
    StatsTables rec, best;
    RecordOwners owners;
    u8 raw_rec[RR_BYTES], raw_best[RR_BYTES], raw_own[720];
    StatsBases gb = stats_bases_global();
    memset(&rec, 0, sizeof rec);
    sl.data = data ? &rec : NULL;
    ow.slot = slot ? &sl : NULL;
    en.owner = owner ? &ow : NULL;
    en.handle = a[0].v.i;
    if (data) {
        StatsBases rb = stats_bases_record(data);
        stats_tables_get(&rb, &rec, raw_rec);
    }
    stats_tables_get(&gb, &best, raw_best);
    record_owners_get(&owners, raw_own);
    records_merge_player(&en, &best, &owners);
    stats_tables_put(&gb, &best, raw_best);
    record_owners_put(&owners, raw_own);
    return r;
}
const PPPortInfo pp_info_records_merge_player = { "records_merge_player", 0x800C734Cu, "i", 'v', 32, pp_thunk_records_merge_player, 'g' };
