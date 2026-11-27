/*
 * res_chunks.h -- the chunk table of a loaded resource (game/memory/res_chunks_init.c, res_chunks_rebase.c, lookup_with_output.c; the callers
 * res_slot_fixup.c and race/race_load.c).
 *
 * A loaded resource starts with a header of two big-endian words {entries, count}, followed by `count` 12-byte entries {key, offset, size}.
 * In the file `entries` and every `offset` are byte offsets from the header; placing the resource makes them absolute (the original adds the
 * header's address; the top bit of `entries` then marks the table as placed). Those words are bytes of the resource block, so the block keeps
 * the values the original writes: the table holds the header's bytes and the address the original gives them (header_addr), and a chunk's
 * bytes are header + (word - header_addr).
 */
#ifndef RES_CHUNKS_H
#define RES_CHUNKS_H
#include "native/types.h"

typedef struct ResChunks {
    u8 *header;          /* the resource's bytes: the header, then the entries and the chunks */
    u32 header_addr;     /* the address the original gives the header: the base of the absolute words */
    s32 count;           /* the number of entries */
    u8 *entries;         /* the first 12-byte entry */
} ResChunks;

#define RES_ENTRIES_MAX 0x4000          /* a table longer than this is no resource of the game */
#define RES_ENTRY_SIZE 12u

/* the big-endian word at p of the resource's bytes */
static inline u32 res_be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | (u32)p[3]; }
static inline void res_be32_put(u8 *p, u32 w) { p[0] = (u8)(w >> 24); p[1] = (u8)(w >> 16); p[2] = (u8)(w >> 8); p[3] = (u8)w; }

/* the bytes an absolute word of the table names */
static inline u8 *res_chunks_at(const ResChunks *t, u32 word) { return t->header + (word - t->header_addr); }
/* the absolute word the original holds for the bytes at p of the resource (NULL: 0) */
static inline u32 res_chunks_word(const ResChunks *t, const void *p) { return p != NULL ? t->header_addr + (u32)((const u8 *)p - t->header) : 0u; }

void pp_res_chunks_init(ResChunks *table, void *header_block, u32 header_addr);
void pp_res_chunks_rebase(ResChunks *table, void *block, u32 block_addr, u32 delta);
void *pp_lookup_with_output(ResChunks *table, s32 key, s32 *out);
#endif
