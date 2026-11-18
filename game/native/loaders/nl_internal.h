/*
 * nl_internal.h -- the loaded-resource record shared by the format loaders (not part of the API).
 */
#ifndef NL_INTERNAL_H
#define NL_INTERNAL_H

#include "nl_core.h"
#include "nl_dl.h"
#include "nl_objs.h"

typedef struct NlFmtOps {
    NlFormat fmt;
    const char *name;
    int  (*load)(NlRes *r, const u8 *file, size_t size, const char **err);
    size_t (*serialize)(const NlRes *r, u8 *out, size_t cap);
    void (*release)(NlRes *r);
} NlFmtOps;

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
};

/* typed arrays: register an array of `n` records of `stride` file bytes at file offset `off` */
void *nl_alloc(size_t n);       /* zeroed, aborts on failure */

/* a file offset to a pointer into the blob (NULL when beyond the file) */
static inline u8 *nl_blob_at(const NlRes *r, u32 off) { return off <= r->size ? r->blob + off : NULL; }

/* the N64 address of a native pointer, or the fallback when it is not registered */
u32 nl_n64_of(const NlRes *r, const void *p);

extern const NlFmtOps nl_ops_objs;
extern const NlFmtOps nl_ops_blob;      /* verbatim formats: the file as typed regions described by a layout */

#endif
