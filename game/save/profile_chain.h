/*
 * profile_chain.h -- the handle chain of a player profile, as the profile accessors of game/save walk it.
 *
 * A profile handle (the "owner" argument) points at the owner record, whose first word points at the object record, whose +44 word
 * points at the resource record, whose first word points at the profile data (the "fields") with the saved bytes. The native model
 * has no record types for these four (they are untyped placeholder blocks and heap blocks of the profile slots), so the accessors
 * take typed pointers to the shapes below: each holds the members the accessors read, in native layout, with real pointers
 * between them. The registry thunk builds the chain from the image (profile_chain_build) so that diffcheck can run the accessors;
 * the shapes are replaced by the model's record types when the naming lane gives the profile records (plans/native-conversion.md,
 * "What is open").
 */
#ifndef PROFILE_CHAIN_H
#define PROFILE_CHAIN_H
#include "pp_rt.h"
#include "native/nat.h"

typedef struct ProfileFields {
    s8 b76;         /* the track of the modes without a field of their own (+76) */
    s8 modeA[10];   /* +80: one option byte per selector 21..24 and 26..31 */
    s8 b96;         /* the track of mode 6 */
    s8 b112;        /* the track of mode 4 */
    s8 b132;        /* the track of mode 5 */
} ProfileFields;
typedef struct ProfileResource { ProfileFields *fields; } ProfileResource;
typedef struct ProfileObject { ProfileResource *resource; } ProfileObject;
typedef struct ProfileOwner { ProfileObject *object; } ProfileOwner;

/* thunk side: one byte / word of the image as the game reads it (the member that holds it) */
static inline u32 profile_chain_word(u32 n64) { return nat_peek_u32(n64); }
static inline s8 profile_chain_byte(u32 n64)
{
    return (s8)(profile_chain_word(n64 & ~3u) >> (24 - 8 * (n64 & 3u)));
}

/* Build the chain of the handle at N64 address `owner` in the storage given; returns the owner shape (its pointers are NULL where the
 * image word is 0). */
static inline ProfileOwner *profile_chain_build(u32 owner, ProfileOwner *w, ProfileObject *o, ProfileResource *r, ProfileFields *f)
{
    u32 obj = profile_chain_word(owner);
    u32 res = obj ? profile_chain_word(obj + 44u) : 0;
    u32 fld = res ? profile_chain_word(res) : 0;
    int k;
    memset(f, 0, sizeof *f);
    w->object = obj ? o : NULL;
    o->resource = res ? r : NULL;
    r->fields = fld ? f : NULL;
    if (fld) {
        f->b76 = profile_chain_byte(fld + 76u);
        for (k = 0; k < 10; k++)
            f->modeA[k] = profile_chain_byte(fld + 80u + (u32)k);
        f->b96 = profile_chain_byte(fld + 96u);
        f->b112 = profile_chain_byte(fld + 112u);
        f->b132 = profile_chain_byte(fld + 132u);
    }
    return w;
}
#endif
