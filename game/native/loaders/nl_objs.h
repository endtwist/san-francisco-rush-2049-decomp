/*
 * nl_objs.h -- OBJS containers as native structs: models, textures, palettes, images, display lists, paths.
 *
 * 82 of the 183 resources are OBJS containers: the 16 font atlases (22..37), the front-end, HUD, race
 * effect and battle art (54..87), the 13 car models (88..100) and the 19 level geometries (101..119).
 * The file is a chunk table at its end and the chunks it points to (IMAG, TXLD, OBHD, PLHD, TXHD, OBJS
 * and, for seven levels, PATH and PTHD). The original loader (res_slot_fixup) makes every offset absolute;
 * here the offsets are pointers into the native objects, and nothing is relocated by address arithmetic.
 *
 * Layout of the records is that of the ROM (references/cars-and-models.md, display-lists-and-textures.md,
 * tracks-and-roads.md); fields no code was found to use are named unk_<offset>.
 */
#ifndef NL_OBJS_H
#define NL_OBJS_H

#include "nl_core.h"

/* one level of detail of a model: its display list and vertex pool */
typedef struct NlModelLevel {
    u16 tex;        /* +0x18+16k: texture of the level (bits 0..9: index in the model list's texture table, bits 10..: the list) */
    u16 flags;      /* +0x1A+16k: bit 0 texture load, 1 palette reload, 2 prim colour, 4 clamp, 15 texture of the level (tex) */
    f32 dist;       /* +0x1C+16k: switch distance (k < 3), cull distance for the last level */
    u8 *dl;         /* +0x20+16k: display list (byte command buffer); NULL when the level is unused */
    u8 *vtx;        /* +0x24+16k: vertex pool base; NULL when unused */
    u32 raw_dl;     /* the word at +0x20+16k when the level is unused (k >= nlevels): kept verbatim */
    u32 raw_vtx;
} NlModelLevel;

/* OBHD record, 0x58 bytes */
typedef struct NlModel {
    char name[12];      /* +0x00, NUL-padded */
    u32  fmt;           /* +0x0C: format word 0x1007xxxx, or the tail of a 13..16 character name */
    f32  radius;        /* +0x10: bounding radius */
    u16  unk_14;        /* +0x14 */
    s16  nlevels;       /* +0x16 */
    NlModelLevel level[4];
} NlModel;

/* TXHD record, 0x24 bytes */
typedef struct NlTexture {
    char name[16];      /* +0x00 */
    u16  width;         /* +0x10 */
    u16  height;        /* +0x12 */
    u8   siz;           /* +0x14 */
    u8   fmt;           /* +0x15 */
    s16  palette;       /* +0x16: palette index, -1 none */
    u8  *image;         /* +0x18: texels (into the IMAG chunk) or, for a display-list texture, the TXLD list */
    u32  flags;         /* +0x1C: bit 27 = swap this pointer in flipbook animation */
    u32  unk_20;        /* +0x20 */
} NlTexture;

/* PLHD record, 0x18 bytes */
typedef struct NlPalette {
    char name[16];      /* +0x00 */
    u8   first;         /* +0x10: first palette entry the record loads */
    u8   last;          /* +0x11: last entry */
    u16  unk_12;        /* +0x12 */
    u8  *colors;        /* +0x14: palette entries (into the IMAG chunk) */
} NlPalette;

/* PATH key, 0x44 bytes */
typedef struct NlPathKey {
    f32 pos[3];         /* +0x00 */
    f32 dir[3];         /* +0x0C: unit vector to the next key */
    f32 scale[3];       /* +0x18 */
    f32 quat[4];        /* +0x24: x y z w */
    f32 seg_len;        /* +0x34 */
    f32 seg_time;       /* +0x38 */
    f32 speed;          /* +0x3C */
    u32 flags;          /* +0x40 */
} NlPathKey;

/* PTHD record, 0x24 bytes (level geometry only) */
typedef struct NlPathHead {
    char name[16];      /* +0x00 */
    u32  flags;         /* +0x10 */
    s16  nkeys;         /* +0x14 */
    s16  sound;         /* +0x16 */
    void *link;         /* +0x18: an IMAG address, or for a TRIGGER the linked PTHD record */
    NlPathKey *keys;    /* +0x1C: first PATH key */
    u32  unk_20;        /* +0x20: runtime animation record, object id or -1 */
} NlPathHead;

/* one chunk-table entry; data is the chunk's native storage (typed array or a place in the blob) */
typedef struct NlChunk {
    char tag[4];
    u8  *data;
    u32  aux;           /* count of records, or byte size, depending on the tag */
} NlChunk;

typedef struct NlObjs {
    NlChunk    *chunks;       /* the chunk table */
    int         nchunks;
    u8         *imag;         /* IMAG chunk (texel and palette data), NULL if absent */
    u32         imag_size;
    u8         *txld;         /* TXLD chunk (texture-load display lists) */
    u32         txld_size;
    u8         *objs;         /* OBJS chunk (display lists, vertex pools) */
    u32         objs_size;
    NlModel    *models;       /* OBHD */
    int         nmodels;
    NlTexture  *textures;     /* TXHD */
    int         ntextures;
    NlPalette  *palettes;     /* PLHD */
    int         npalettes;
    NlPathHead *paths;        /* PTHD */
    int         npaths;
    NlPathKey  *keys;         /* PATH */
    int         nkeys;        /* byte size / 0x44 */
    int         mirrored;     /* the slot's mirror byte: triangle winding currently flipped */
} NlObjs;

const NlObjs *nl_res_objs(const NlRes *r);
/* Mirror mode switched after the load (res_models_mirror_apply): flip every model's winding if the state
 * differs from the one applied. Returns the number of display-list problems met. */
int nl_objs_mirror_apply(NlRes *r, int mirror);
/* The model named `name`, or NULL. */
const NlModel *nl_objs_find_model(const NlObjs *o, const char *name);

#endif
