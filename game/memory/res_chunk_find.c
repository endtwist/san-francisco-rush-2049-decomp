/*
 * res_chunk_find — finds a chunk entry by its 4-character key.
 *
 * A parsed chunk table has an entry count and a pointer to 12-byte entries whose first word is the
 * key. Returns the first entry with the given key, or NULL if there is none or the table is null.
 *
 * ROM: 0x80096B00 (92 bytes)
 */
#include "native/types.h"

typedef struct ResChunk {
    s32 key;
    s32 offset;                /* the chunk's data, relative to the header until the table is relocated */
    s32 count_or_size;         /* a count or a byte size, depending on the chunk */
} ResChunk;

typedef struct ResChunkTable {
    s32 count;
    ResChunk *tbl;
} ResChunkTable;

ResChunk *pp_res_chunk_find(const ResChunkTable *h, s32 key);

ResChunk *pp_res_chunk_find(const ResChunkTable *h, s32 key)
{
    s32 i;
    if (h == NULL)
        return NULL;
    for (i = 0; i < h->count; i++) {
        if (h->tbl[i].key == key)
            return &h->tbl[i];
    }
    return NULL;
}
