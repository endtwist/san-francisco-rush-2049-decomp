/*
 * nat_s3d.h -- the MusyX 3D sound records (Emitter, S3dListener) reached from a global block.
 *
 * The emitter list head (s3d.emitter_list), the listener list head (s3d.listeners) and the `object` word of a start-queue or running node name records
 * that the application allocated: native objects of the application, typed pointers in the model. These two accessors are the record the word names.
 */
#ifndef NAT_S3D_H
#define NAT_S3D_H
#include "native/types.h"

static inline Emitter *nat_emitter(const Emitter *word)
{
    return (Emitter *)word;
}

static inline S3dListener *nat_s3d_listener(const S3dListener *word)
{
    return (S3dListener *)word;
}

#endif
