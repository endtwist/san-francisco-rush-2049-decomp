/*
 * nat_profile_view.h -- the profile chain of profile_types.h (ProfileOwner, ProfileObject, ProfileResource, NlProfile) made from the typed model chain
 * default_car_t -> ProfileSlot -> ProfileData -> ProfileBlock, for the functions that take the profile as that chain (player_coin_count).
 *
 * The profile block of the model is the note image from +0 to +0x810 (nat_profile_blk.h): its byte regions hold the profile's big-endian bytes, the
 * words the model keeps as u32 members (the checksums) are host-order, so the checksum words of the parsed NlProfile are not the image's. The readers of
 * the view take values out of the byte regions (best times, coins, mileage, options); a reader of a checksum parses the image itself.
 * Nothing is read through an address and nothing is allocated: the view lives in the caller's ProfileView.
 */
#ifndef NAT_PROFILE_VIEW_H
#define NAT_PROFILE_VIEW_H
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
    if (slot->next != NULL) {
        v->object.resource = &v->resource;
        if (slot->next->data != NULL) {
            nl_profile_parse(&v->fields, (const u8 *)slot->next->data, sizeof(ProfileBlock));
            v->resource.fields = &v->fields;
        }
    }
    return &v->owner;
}
#endif
