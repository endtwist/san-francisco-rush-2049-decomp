/*
 * res_chunk_find — finds a chunk entry by its 4-character key.
 *
 * A parsed chunk table has a count (+4) and a pointer to 12-byte entries (+8)
 * whose first word is the key. Returns the address of the first entry with the
 * given key, or 0 if there is none or the table is null.
 *
 * ROM: 0x80096B00 (92 bytes)
 * Native: the chunk table of a loaded resource as typed structs (count, table of 12-byte entries); the thunk copies the table into a buffer (nat_nb.h) because resource blocks are not state of the model.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

typedef struct ResChunk {
    s32 key;
    s32 unk_4;
    s32 unk_8;
} ResChunk;                    /* 12 bytes in the file */

typedef struct ResChunkTable {
    s32 count;                 /* N64 +0x4 */
    ResChunk *tbl;             /* N64 +0x8 */
} ResChunkTable;

ResChunk *pp_res_chunk_find(const ResChunkTable *h, s32 key);

/* The entry with the given key in the chunk table of a resource, or NULL. */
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
