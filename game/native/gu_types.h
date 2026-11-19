/*
 * gu_types.h -- the libultra graphics records native code builds (the layout of libultra's gbi.h, byte members, so no byte order).
 *
 *   GuLight    one directional light: ambient colour, colour, direction (signed, 1.7 fixed point)  16 bytes (Light_t)
 *   GuLookAt   the two lights of a LookAt (the right and the up vector of the view)                32 bytes (LookAt)
 */
#ifndef GU_TYPES_H
#define GU_TYPES_H
#include "pp_rt.h"

typedef struct GuLight {
    u8 col[3];
    u8 pad1;
    u8 colc[3];
    u8 pad2;
    s8 dir[3];
    u8 pad3;
    u8 align[4];                /* Light_t is padded to 16 bytes (the union with a long long) */
} GuLight;

typedef struct GuLookAt {
    GuLight l[2];
} GuLookAt;


/* a fixed-point matrix as libultra lays out Mtx: 16 words, the integer parts of the 4x4 in the first eight and the fractions in the last eight */
typedef struct GuMtx {
    u32 w[16];
} GuMtx;

#endif
