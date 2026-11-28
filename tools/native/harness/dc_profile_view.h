/*
 * dc_profile_view.h -- the profile chain of profile_types.h (ProfileOwner -> ProfileObject -> ProfileResource -> NlProfile) for the harness entries of the
 * profile getters that take the chain: built from the profile handle (the N64 address of the word that points at the slot record) by reading the image of
 * the case, so it holds for a profile block that no model object stands for (a block of a heap chunk). The slot's link is at +44, the profile bytes are
 * the 0x810 bytes the link's first word points at.
 */
#ifndef DC_PROFILE_VIEW_H
#define DC_PROFILE_VIEW_H
#include "../tools/native/harness/n64_ser.h"
#include <stdlib.h>
#include "n64_thunk.h"
#include "native/profile_types.h"

typedef struct DcProfileView {
    ProfileOwner owner;
    ProfileObject object;
    ProfileResource resource;
    NlProfile fields;
} DcProfileView;

/* the chain of the slot record at N64 address `slot` (0: no chain) */
static inline DcProfileView *dc_profile_view_at(u32 slot)
{
    DcProfileView *v = (DcProfileView *)calloc(1, sizeof *v);
    u32 link = slot ? n64_peek_u32(slot + 44) : 0;
    u32 block = link ? n64_peek_u32(link) : 0;
    u8 bytes[NL_PROFILE_SIZE];
    u32 i;

    for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
        u32 w = block ? n64_peek_u32(block + i) : 0;
        bytes[i] = (u8)(w >> 24);
        bytes[i + 1] = (u8)(w >> 16);
        bytes[i + 2] = (u8)(w >> 8);
        bytes[i + 3] = (u8)w;
    }
    nl_profile_parse(&v->fields, bytes, sizeof bytes);
    v->resource.fields = block ? &v->fields : NULL;
    v->object.resource = link ? &v->resource : NULL;
    v->owner.object = slot ? &v->object : NULL;
    return v;
}

/* the chain of the profile handle: the N64 address of the word that points at the slot record */
static inline DcProfileView *dc_profile_view(u32 handle)
{
    return dc_profile_view_at(n64_peek_u32(handle));
}
#endif
