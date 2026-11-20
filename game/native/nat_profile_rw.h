/*
 * nat_profile_rw.h -- the profile chain of profile_types.h for a function that writes the profile (harness glue, not game code).
 *
 * nat_thunk.h hands read-only views of the chain (slot -> object -> resource -> NlProfile). A function that sets a field of the profile needs the
 * NlProfile to be the thing the state holds: here the thunk parses the 0x810 bytes the chain ends at, the function writes members of the NlProfile,
 * and nat_profile_flush serializes it (nl_profile_serialize) and writes the bytes that changed back to the state words. The function calls the flush
 * before a replayed callee that reads the profile (the recorded call reads the words the writes made) and the thunk calls it once more at the end.
 * In the end state the NlProfile is the profile of the player and no flush exists.
 */
#ifndef NAT_PROFILE_RW_H
#define NAT_PROFILE_RW_H
#include <stdlib.h>
#include <string.h>
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/profile_types.h"

typedef struct NatProfileView {
    NlProfile *profile;
    u32 fields;                       /* N64 address of the 0x810 bytes */
    u8 orig[NL_PROFILE_SIZE];         /* the bytes as the state held them */
    ProfileOwner owner;
    ProfileObject object;
    ProfileResource resource;
} NatProfileView;

#define NAT_PROFILE_VIEWS 4
static NatProfileView *nat_profile_views[NAT_PROFILE_VIEWS];
static int nat_profile_nviews;

/* the chain for the slot at N64 address `slot` (NULL for slot 0): object word, its handle word, the handle's payload word, then the profile bytes */
static inline ProfileOwner *nat_profile_owner_rw(u32 slot)
{
    NatProfileView *v;
    u32 obj, handle, fields, i;
    if (slot == 0)
        return NULL;
    if (nat_profile_nviews == NAT_PROFILE_VIEWS)
        pp_fault("nat_profile_rw: too many views", slot);
    v = (NatProfileView *)calloc(1, sizeof *v);
    obj = nat_word_get(slot);
    handle = obj ? nat_word_get(obj + 44) : 0;
    fields = handle ? nat_word_get(handle) : 0;
    v->profile = (NlProfile *)calloc(1, sizeof *v->profile);
    for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
        u32 w = fields ? nat_word_get(fields + i) : 0;
        v->orig[i] = (u8)(w >> 24); v->orig[i + 1] = (u8)(w >> 16); v->orig[i + 2] = (u8)(w >> 8); v->orig[i + 3] = (u8)w;
    }
    nl_profile_parse(v->profile, v->orig, sizeof v->orig);
    v->fields = fields;
    v->resource.fields = fields ? v->profile : NULL;
    v->object.resource = handle ? &v->resource : NULL;
    v->owner.object = obj ? &v->object : NULL;
    nat_profile_views[nat_profile_nviews++] = v;
    return &v->owner;
}

/* write the bytes of every view that differ from the state back, word by word */
static inline void nat_profile_flush(void)
{
    int k;
    for (k = 0; k < nat_profile_nviews; k++) {
        NatProfileView *v = nat_profile_views[k];
        u8 now[NL_PROFILE_SIZE];
        u32 i;
        if (v->fields == 0 || nl_profile_serialize(v->profile, now, sizeof now) == 0)
            continue;
        for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
            if (memcmp(now + i, v->orig + i, 4) != 0) {
                nat_word_put(v->fields + i, (u32)now[i] << 24 | (u32)now[i + 1] << 16 | (u32)now[i + 2] << 8 | now[i + 3]);
                memcpy(v->orig + i, now + i, 4);
            }
        }
    }
}

static inline void nat_profile_release(void)
{
    while (nat_profile_nviews > 0) {
        NatProfileView *v = nat_profile_views[--nat_profile_nviews];
        free(v->profile);
        free(v);
    }
}
#endif
