/*
 * profile_types.h -- how native code reaches the player profile.
 *
 * The ported code reached the profile through three loads from a profile slot: slot -> +0 the object (what the Controller Pak
 * layer loaded the note into), object -> +44 the resource handle, handle -> +0 the resource's `fields`, which is the 0x810-byte
 * profile. Native code states that chain as three records with one pointer each and ends in the loader's typed profile
 * (native/loaders/nl_save.h, NlProfile: every field named, host byte order); no offset arithmetic, no byte access.
 *
 *     ProfileOwner   the slot the game code holds (players[i].handle, the slot table at 0x80146150)   .object
 *     ProfileObject  the loaded note                                                                .resource
 *     ProfileResource the handle's payload                                                          .fields
 *
 * The members are the pointers the code follows; the N64 offsets (0, 44, 0) are in the comments of the converted functions. A
 * slot of the save pak layer, once that layer is native, is made with these types.
 */
#ifndef PROFILE_TYPES_H
#define PROFILE_TYPES_H
#include "pp_rt.h"
#include "native/loaders/nl_core.h"
#include "native/loaders/nl_save.h"

/* `fields_n64` and `note_n64` are the N64 words behind the typed pointers (the profile image's address, the pak note image at +8 of the object): a writer of the profile
 * hands them to the callees that still take the pak note and the dirty range as addresses (pak_note_mark_dirty); the end state passes the pointers. */
typedef struct ProfileResource { NlProfile *fields; u32 fields_n64; } ProfileResource;   /* handle payload, N64 +0 */
typedef struct ProfileObject { ProfileResource *resource; u32 note_n64; } ProfileObject;   /* N64 +44; the note image N64 +8 */
typedef struct ProfileOwner { ProfileObject *object; } ProfileOwner;            /* N64 +0 */

#endif
