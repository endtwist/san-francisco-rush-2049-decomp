/*
 * nl_internal.h -- the loaded-resource record shared by the format loaders (not part of the API).
 */
#ifndef NL_INTERNAL_H
#define NL_INTERNAL_H

#include "nl_core.h"
#include "nl_dl.h"
#include "nl_objs.h"
#include "nl_formats.h"

typedef struct NlFmtOps {
    NlFormat fmt;
    const char *name;
    int  (*load)(NlRes *r, const u8 *file, size_t size, const char **err);
    size_t (*serialize)(const NlRes *r, u8 *out, size_t cap, int final);
    void (*release)(NlRes *r);
} NlFmtOps;

/* a typed array of pointer-free records read from the file (layouts.spec) */
typedef struct NlArr {
    const char *what;
    u32 off, stride, count, nstride;
    void *arr;
    void (*write)(const void *src, u8 *dst);
} NlArr;
#define NL_MAXARR 1024
/* an array of 32-bit file-offset words held as host pointers */
typedef struct NlParr {
    u32 off, count;
    int null_zero;     /* a zero word is NULL (else it is the pointer to offset 0) */
    int relocate;      /* the final form turns the offset into an N64 address */
    void **arr;
} NlParr;
#define NL_MAXPARR 16

struct NlRes {
    int          id;
    const NlFmtOps *ops;
    NlLoadParams p;
    NlAddrMap    map;
    size_t       size;         /* size of the file == size of the block the original loader fills */
    u8          *blob;         /* the file's bytes that no typed struct holds (typed areas are zero) */
    size_t       typed;        /* bytes of the file held in typed fields */
    size_t       nptr;         /* pointer fields converted */
    void        *data;         /* format content (NlObjs, ...) */
    NlDlStats    dl;           /* display-list problems met while loading */
    int          bad_ptrs;     /* pointer fields whose target did not resolve */
    NlArr        arrs[NL_MAXARR];
    int          narr;
    NlParr       parr[NL_MAXPARR];
    int          nparr;
};

/* typed arrays: register an array of `n` records of `stride` file bytes at file offset `off` */
void *nl_alloc(size_t n);       /* zeroed, aborts on failure */

/* a file offset to a pointer into the blob (NULL when beyond the file) */
static inline u8 *nl_blob_at(const NlRes *r, u32 off) { return off <= r->size ? r->blob + off : NULL; }

/* the N64 address of a native pointer, or the fallback when it is not registered */
u32 nl_n64_of(const NlRes *r, const void *p);

/*
 * Typed arrays: `count` records of `stride` file bytes at file offset `off` are read into `nstride`-byte native
 * structs (rd), their file bytes leave the blob, and the array is registered in the address map. Returns the
 * array (NULL for count 0 or on error with *err set).
 */
void *nl_arr_add(NlRes *r, const u8 *file, const char *what, u32 off, u32 count, u32 stride, u32 nstride,
                 void (*rd)(void *dst, const u8 *src), void (*wr)(const void *src, u8 *dst), const char **err);
void  nl_arrs_write(const NlRes *r, u8 *out);
/* a file offset as a native pointer: into a typed array (on a record boundary) or the blob; NULL = bad */
u8   *nl_ptr_from(NlRes *r, u32 off);
/* a native pointer as the word the file / the game's RAM holds: the file offset, or the N64 address (final) */
u32   nl_ptr_word(const NlRes *r, const void *p, int final);
int   nl_typed_mark(NlRes *r, u32 off, u32 n);   /* bytes the loader holds in typed fields: out of the blob */
void **nl_parr_add(NlRes *r, const u8 *file, const char *what, u32 off, u32 count, int null_zero, int relocate);
void  nl_parrs_write(const NlRes *r, u8 *out, int final);
void  nl_arrs_release(NlRes *r);
/* the common start of every loader: the blob (a copy of the file) and its map entry */
int   nl_blob_start(NlRes *r, const u8 *file, size_t size);

/* scalar array readers / writers for nl_arr_add */
void nl_rd_u32(void *dst, const u8 *src);  void nl_wr_u32(const void *src, u8 *dst);
void nl_rd_u16(void *dst, const u8 *src);  void nl_wr_u16(const void *src, u8 *dst);
void nl_rd_u8(void *dst, const u8 *src);   void nl_wr_u8(const void *src, u8 *dst);

extern const NlFmtOps nl_ops_objs;
extern const NlFmtOps nl_ops_blob;      /* verbatim formats: the file as typed regions described by a layout */

#endif
