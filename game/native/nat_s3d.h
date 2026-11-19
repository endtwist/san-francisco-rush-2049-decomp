/*
 * nat_s3d.h -- the MusyX 3D sound records (Emitter, S3dListener) reached from a global block.
 *
 * The emitter list head (s3d.emitter_list), the listener list head (s3d.listeners) and the `object` word of a start-queue or running
 * node name records that the application allocated: no root of the model holds them. The import turns a pointer word of a global block
 * into a token (an address the model has no member at); the record itself is made on first use, and the pointers inside a record
 * (next / previous) are typed and already point at records. These two helpers make the record behind a global word. Harness glue: with
 * a real native heap the word is the pointer and the helpers are the identity.
 */
#ifndef NAT_S3D_H
#define NAT_S3D_H
#include "native/nat.h"

static inline Emitter *nat_emitter(const Emitter *word)
{
    return word ? (Emitter *)nat_obj_at(NAT_SID_Emitter, nat_map_n64(word)) : NULL;
}

static inline S3dListener *nat_s3d_listener(const S3dListener *word)
{
    return word ? (S3dListener *)nat_obj_at(NAT_SID_S3dListener, nat_map_n64(word)) : NULL;
}

#endif
