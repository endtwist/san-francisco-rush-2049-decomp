/*
 * nl_core.h -- native resource loaders: shared types.
 *
 * The native loaders turn a decoded ROM resource (the res/NNN_*.bin files the web build ships) into
 * ordinary C structs with real pointers, and register the N64 address every object had in the original
 * game's memory in an address map. Nothing here reads or writes an emulated memory image.
 *
 * Rules (references/code-conventions.md, "Staying N64-portable"):
 *  - the resource files are big-endian; every field is converted when it is read (nl_be*), never by
 *    reinterpreting bytes;
 *  - structs hold host pointers; the N64 address of an object is its registered base plus its offset,
 *    asked of the address map, never stored in the struct;
 *  - display lists stay byte command buffers (they are output for the GPU, not game state): their words
 *    are kept in the relocated form the original loader leaves, and the renderer resolves the addresses
 *    through the address map;
 *  - no function here includes or calls anything of the emulated runtime (pp_*, LD/ST, LDR/STR).
 */
#ifndef NL_CORE_H
#define NL_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t  s32;
typedef float    f32;

/* ---- big-endian field access (the files and the serialized images are big-endian) ---------------- */
static inline u16 nl_be16(const u8 *p) { return (u16)((p[0] << 8) | p[1]); }
static inline u32 nl_be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static inline f32 nl_bef32(const u8 *p)
{
    u32 w = nl_be32(p);
    f32 f;
    memcpy(&f, &w, 4);
    return f;
}
static inline void nl_put16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void nl_put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static inline void nl_putf32(u8 *p, f32 f)
{
    u32 w;
    memcpy(&w, &f, 4);
    nl_put32(p, w);
}

/* ---- the address map ---------------------------------------------------------------------------- */
/*
 * One entry per native object (a blob, a typed array) that had an address in the original console memory.
 * `n64` is where the original game had it; `host` is where it is now. A pointer is converted to the
 * N64 address by nl_map_n64() (for serialization, hashing, the renderer's display-list words) and an
 * N64 address back to a pointer by nl_map_host(). Addresses are matched on their low 24 bits plus
 * the 0x80 segment byte, so both 0x8xxxxxxx and the 24-bit form the display lists carry resolve.
 */
typedef struct NlMapEnt {
    u32   n64;          /* first N64 address */
    u32   size;         /* bytes the object spans in the N64 image */
    void *host;
    u32   host_size;    /* bytes it spans in host memory */
    u32   elem_n64;     /* arrays of structs: record size in the N64 image (0: plain bytes, 1:1 mapping) */
    u32   elem_host;    /* and in host memory (sizeof the native struct) */
    const char *what;
} NlMapEnt;

typedef struct NlAddrMap {
    NlMapEnt *e;
    int       n, cap;
} NlAddrMap;

void  nl_map_init(NlAddrMap *m);
void  nl_map_free(NlAddrMap *m);
/* register [n64, n64+size) for `host` (size may be 0: a one-past-the-end marker is still found) */
int   nl_map_add(NlAddrMap *m, u32 n64, u32 size, void *host, const char *what);
/* register an array of `count` native structs of `elem_host` bytes that had `elem_n64`-byte records: the
 * address of element i is n64 + i * elem_n64 (pointers into the middle of a record do not convert) */
int   nl_map_add_array(NlAddrMap *m, u32 n64, u32 elem_n64, void *host, u32 elem_host, u32 count, const char *what);
void *nl_map_host(const NlAddrMap *m, u32 n64);                 /* NULL: not registered */
u32   nl_map_n64(const NlAddrMap *m, const void *host);         /* 0: not registered */
/* the entry containing the N64 address / host pointer (inclusive of the end), or NULL */
const NlMapEnt *nl_map_find_n64(const NlAddrMap *m, u32 n64);
const NlMapEnt *nl_map_find_host(const NlAddrMap *m, const void *host);

/* ---- the loaded resource ------------------------------------------------------------------------ */
typedef enum NlFormat {
    NL_FMT_NONE = 0,
    NL_FMT_OBJS,          /* chunked container: models, textures, palettes, images, display lists, paths */
    NL_FMT_STRINGS,       /* language string table */
    NL_FMT_FONT_METRICS,  /* font glyph table */
    NL_FMT_PLACEMENT,     /* level placement */
    NL_FMT_ROAD,          /* road and collision */
    NL_FMT_ROUTE,         /* drone / AI route */
    NL_FMT_MUSYX_POOL,    /* MusyX project / sound bank data (ids 6..8) */
    NL_FMT_SONG,          /* MusyX song (ids 10..21) */
    NL_FMT_SAMPLES,       /* raw sample pool (id 9): streamed, never resident */
    NL_FMT_COUNT
} NlFormat;

const char *nl_format_name(NlFormat f);
NlFormat    nl_format_of_id(int res_id);   /* -1 ids and unknown ids give NL_FMT_NONE */

/* What the original loader reads from the game's state while it relocates (res_slot_fixup). */
typedef struct NlLoadParams {
    u32 base;        /* N64 address the resource block was loaded at */
    u32 flags;       /* relocation mask: 2 / 4 for 1 / 2 human players, 16 / 8 for high / low detail option */
    int mirror;      /* mirror mode: triangle winding is flipped at load */
    int first;       /* first load (not a relocation after a heap move) */
} NlLoadParams;

typedef struct NlRes NlRes;

/* Parse a decoded resource file. `file` is only read. Returns NULL (with *err set) on a malformed file. */
NlRes *nl_res_load(int res_id, const u8 *file, size_t size, const NlLoadParams *p, const char **err);
void   nl_res_free(NlRes *r);

NlFormat      nl_res_format(const NlRes *r);
int           nl_res_id(const NlRes *r);
const NlAddrMap *nl_res_map(const NlRes *r);
size_t        nl_res_file_size(const NlRes *r);
/* the N64 address the native object `p` of this resource had (0: not an object of it) */
u32           nl_res_n64(const NlRes *r, const void *p);
/*
 * The bytes the original loader leaves in memory at [base, base + size): serialize the native structs
 * back, converting every pointer to its N64 address. Returns the byte count, 0 on a too-small buffer.
 */
size_t        nl_res_serialize(const NlRes *r, u8 *out, size_t cap);
/* The address of a place outside every resource's objects that a serialized pointer names (the game's own block a model level's display list was
 * pointed at: the track select's venue models): set by the owner of the other places (native/res_typed.c), 0 when it names none. NULL: such
 * a pointer serializes as 0. */
extern u32 (*nl_outside_n64)(const void *p);
/* The same resource as it is right after the game's res_load, before any second-stage loader (lang_text_parse,
 * the venue loader, road_data_load, audio_init) turned file offsets into addresses. */
size_t        nl_res_serialize_loaded(const NlRes *r, u8 *out, size_t cap);

/* What the original loader stores in the per-slot tables (OBHD 0x801161F4, TXHD 0x80151AE8, PLHD 0x80138670,
 * the level PTHD pair/D4): the chunk's N64 address and its count. All zero for formats without. */
typedef struct NlSlotTables {
    u32 objs_ptr, objs_count;
    u32 texs_ptr, texs_count;
    u32 pals_ptr, pals_count;
    u32 pthd_ptr, pthd_count;
} NlSlotTables;
int nl_res_slot_tables(const NlRes *r, NlSlotTables *t);   /* 1 when the format has them */
int nl_res_dl_problems(const NlRes *r);    /* display-list addresses that did not resolve / ran off a buffer */
int nl_res_bad_pointers(const NlRes *r);   /* pointer fields whose target was not on a record boundary or outside */

/* Coverage: how the bytes of the file are held. */
typedef struct NlCoverage {
    size_t total;        /* file bytes */
    size_t typed;        /* bytes held in typed struct fields (named or spare fields of a described record) */
    size_t image;        /* OBJS: texel and palette data (IMAG), byte buffers by design */
    size_t display_list; /* OBJS: display lists and vertex pools (TXLD, OBJS): byte command buffers by design */
    size_t other;        /* any other bytes kept as an opaque run (event streams, packed lists, string text, samples) */
    size_t pointers;     /* number of pointer fields converted */
} NlCoverage;
void nl_res_coverage(const NlRes *r, NlCoverage *c);

#endif
