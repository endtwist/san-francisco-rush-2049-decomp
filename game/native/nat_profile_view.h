/*
 * nat_profile_view.h -- the profile of a player as the ProfileOwner chain of profile_types.h, built from the native objects.
 *
 * A player's profile handle (players[i].handle_48, a default_car_t) holds the ProfileSlot; the slot's link holds the ProfileData
 * whose word is the ProfileBlock, the note's image. The readers of the profile (init_state_begin, unl_recompute) take the
 * chain of profile_types.h that ends in the loader's NlProfile. This builds that chain from the typed pointers: the block's bytes
 * (its members are laid out as the 0x810 bytes of the note; the six checksum words are host-order members and are written
 * big-endian into the image) are parsed into the NlProfile. A handle without a slot gives no object, a slot without a link an
 * object with no resource, a link without a block a resource with no profile. Read-only: nothing is written back.
 */
#ifndef NAT_PROFILE_VIEW_H
#define NAT_PROFILE_VIEW_H
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "native/types.h"
#include "native/profile_types.h"
#include "native/nat_profile_blk.h"

_Static_assert(offsetof(ProfileBlock, opt_sum) == 0x1C && offsetof(ProfileBlock, ctrl_sum) == 0x38 && offsetof(ProfileBlock, sum_a) == 0x48 &&
               offsetof(ProfileBlock, sum_6) == 0x5C && offsetof(ProfileBlock, sum_4) == 0x6C && offsetof(ProfileBlock, sum_5) == 0x80,
               "the checksum members of ProfileBlock are at the note's checksum offsets");

/* the 0x810 bytes of the note image held by a profile block */
static inline void nat_profile_block_image(const ProfileBlock *b, u8 image[NL_PROFILE_SIZE])
{
    memcpy(image, b, sizeof *b);
    pb_put32(image + 0x1C, b->opt_sum);
    pb_put32(image + 0x38, (u32)b->ctrl_sum);
    pb_put32(image + 0x48, b->sum_a);
    pb_put32(image + 0x5C, b->sum_6);
    pb_put32(image + 0x6C, b->sum_4);
    pb_put32(image + 0x80, b->sum_5);
}

/* the chain is one allocation whose first member is the ProfileOwner */
typedef struct NatProfileChain {
    ProfileOwner owner;
    ProfileObject object;
    ProfileResource resource;
    NlProfile profile;
} NatProfileChain;

static inline const ProfileOwner *nat_profile_owner_of(const default_car_t *handle)
{
    NatProfileChain *chain = (NatProfileChain *)calloc(1, sizeof *chain);
    const ProfileSlot *slot = handle != NULL ? handle->object : NULL;
    const ProfileBlock *block = slot != NULL && slot->next != NULL ? slot->next->data : NULL;
    u8 image[NL_PROFILE_SIZE];

    memset(image, 0, sizeof image);
    if (block != NULL)
        nat_profile_block_image(block, image);
    nl_profile_parse(&chain->profile, image, sizeof image);
    chain->resource.fields = block != NULL ? &chain->profile : NULL;
    chain->object.resource = slot != NULL && slot->next != NULL ? &chain->resource : NULL;
    chain->owner.object = slot != NULL ? &chain->object : NULL;
    return &chain->owner;
}

/* releases a chain nat_profile_owner_of made */
static inline void nat_profile_owner_release(const ProfileOwner *owner)
{
    free((void *)owner);
}

#endif
