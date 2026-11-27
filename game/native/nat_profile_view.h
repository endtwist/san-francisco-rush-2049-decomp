/*
 * nat_profile_view.h -- the profile chain of profile_types.h (ProfileOwner, ProfileObject, ProfileResource, NlProfile) made from the typed model chain
 * default_car_t -> ProfileSlot -> ProfileData -> ProfileBlock, for the functions that take the profile as that chain (player_coin_count).
 *
 * The profile block of the model is the note image from +0 to +0x810 (nat_profile_blk.h): its byte regions hold the profile's big-endian bytes, the
 * words the model keeps as u32 members (the checksums) are host-order, so the checksum words of the parsed NlProfile are not the image's. The readers of
 * the view take values out of the byte regions (best times, coins, mileage, options); a reader of a checksum parses the image itself.
 * Nothing is read through an address. nat_profile_view_of fills a caller's ProfileView; nat_profile_owner_of (a default_car entry) and profile_owner_of
 * (a ProfileRef) build the chain as one allocation (checksums written big-endian into the image first) that nat_profile_owner_release frees.
 */
#ifndef NAT_PROFILE_VIEW_H
#define NAT_PROFILE_VIEW_H
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "native/types.h"
#include "native/profile_types.h"
#include "native/nat_profile_blk.h"

typedef struct ProfileView {
    ProfileOwner owner;
    ProfileObject object;
    ProfileResource resource;
    NlProfile fields;
} ProfileView;

/* the chain of the player's profile handle `car` (a default_car entry): no slot gives an owner without object, a slot without data link an object
 * without resource, a link without block a resource without fields (the three levels the chain is read through) */
static inline const ProfileOwner *nat_profile_view_of(ProfileView *v, const default_car_t *car)
{
    const ProfileSlot *slot = car->object;

    memset(v, 0, sizeof *v);
    if (slot == NULL)
        return &v->owner;
    v->owner.object = &v->object;
    v->object.note = slot->note;
    if (slot->next != NULL) {
        v->object.resource = &v->resource;
        if (slot->next->data != NULL) {
            nl_profile_parse(&v->fields, (const u8 *)slot->next->data, sizeof(ProfileBlock));
            v->resource.fields = &v->fields;
        }
    }
    return &v->owner;
}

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

/* the chain of a profile slot (NULL: an owner without object) */
static inline const ProfileOwner *profile_chain_of_slot(const ProfileSlot *slot)
{
    NatProfileChain *chain = (NatProfileChain *)calloc(1, sizeof *chain);
    const ProfileBlock *block = slot != NULL && slot->next != NULL ? slot->next->data : NULL;
    u8 image[NL_PROFILE_SIZE];

    memset(image, 0, sizeof image);
    if (block != NULL)
        nat_profile_block_image(block, image);
    nl_profile_parse(&chain->profile, image, sizeof image);
    chain->resource.fields = block != NULL ? &chain->profile : NULL;
    chain->object.resource = slot != NULL && slot->next != NULL ? &chain->resource : NULL;
    chain->object.note = slot != NULL ? slot->note : NULL;
    chain->owner.object = slot != NULL ? &chain->object : NULL;
    return &chain->owner;
}

/* the chain of the player's profile handle `handle` (a default_car entry) */
static inline const ProfileOwner *nat_profile_owner_of(const default_car_t *handle)
{
    return profile_chain_of_slot(handle != NULL ? handle->object : NULL);
}

/* the chain of a player's profile reference (players[i].profile: the slot it names), read-only */
static inline const ProfileOwner *profile_owner_of(const ProfileRef *ref)
{
    return profile_chain_of_slot(ref != NULL ? ref->slot : NULL);
}

/* releases a chain nat_profile_owner_of / profile_owner_of made */
static inline void nat_profile_owner_release(const ProfileOwner *owner)
{
    free((void *)owner);
}

#endif
