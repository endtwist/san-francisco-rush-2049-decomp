/*
 * nl_res.c -- native resource loaders: the format registry and the common entry points (nl_core.h).
 */
#include "nl_internal.h"
#include <stdlib.h>

const char *nl_format_name(NlFormat f)
{
    switch (f) {
    case NL_FMT_OBJS: return "objs";
    case NL_FMT_STRINGS: return "strings";
    case NL_FMT_FONT_METRICS: return "fontmetrics";
    case NL_FMT_PLACEMENT: return "placement";
    case NL_FMT_ROAD: return "road";
    case NL_FMT_ROUTE: return "route";
    case NL_FMT_MUSYX_POOL: return "musyx-pool";
    case NL_FMT_SONG: return "song";
    case NL_FMT_SAMPLES: return "samples";
    default: return "none";
    }
}

/* the resource table of the ROM (references/rom-and-resources.md "Resource ids") */
NlFormat nl_format_of_id(int id)
{
    if (id < 0 || id > 182)
        return NL_FMT_NONE;
    if (id <= 5) return NL_FMT_STRINGS;
    if (id <= 8) return NL_FMT_MUSYX_POOL;
    if (id == 9) return NL_FMT_SAMPLES;
    if (id <= 21) return NL_FMT_SONG;
    if (id <= 37) return NL_FMT_OBJS;
    if (id <= 53) return NL_FMT_FONT_METRICS;
    if (id <= 119) return NL_FMT_OBJS;
    if (id <= 138) return NL_FMT_PLACEMENT;
    if (id <= 157) return NL_FMT_ROAD;
    return NL_FMT_ROUTE;
}

/* ---- verbatim: a file kept as one byte run (formats not yet described) ------------------------------ */
static int blob_load(NlRes *r, const u8 *file, size_t size, const char **err)
{
    (void)err;
    r->blob = (u8 *)nl_alloc(size + 16);
    memcpy(r->blob, file, size);
    r->size = size;
    nl_map_add(&r->map, r->p.base, (u32)size, r->blob, "blob");
    return 0;
}
static size_t blob_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    (void)final;
    if (cap < r->size)
        return 0;
    memcpy(out, r->blob, r->size);
    return r->size;
}
static void blob_release(NlRes *r) { (void)r; }
const NlFmtOps nl_ops_blob = { NL_FMT_NONE, "blob", blob_load, blob_serialize, blob_release };

extern const NlFmtOps nl_ops_strings, nl_ops_fontmetrics, nl_ops_placement, nl_ops_road, nl_ops_route, nl_ops_song,
    nl_ops_samples, nl_ops_proj, nl_ops_pool, nl_ops_sdir;

static const NlFmtOps *ops_for(NlFormat f, int id)
{
    switch (f) {
    case NL_FMT_OBJS: return &nl_ops_objs;
    case NL_FMT_STRINGS: return &nl_ops_strings;
    case NL_FMT_FONT_METRICS: return &nl_ops_fontmetrics;
    case NL_FMT_PLACEMENT: return &nl_ops_placement;
    case NL_FMT_ROAD: return &nl_ops_road;
    case NL_FMT_ROUTE: return &nl_ops_route;
    case NL_FMT_MUSYX_POOL: return id == 6 ? &nl_ops_proj : id == 7 ? &nl_ops_pool : &nl_ops_sdir;
    case NL_FMT_SONG: return &nl_ops_song;
    case NL_FMT_SAMPLES: return &nl_ops_samples;
    default: return &nl_ops_blob;
    }
}

NlRes *nl_res_load(int res_id, const u8 *file, size_t size, const NlLoadParams *p, const char **err)
{
    static const char *dummy;
    NlRes *r;
    NlFormat f = nl_format_of_id(res_id);
    if (!err)
        err = &dummy;
    *err = NULL;
    if (f == NL_FMT_NONE) {
        *err = "unknown resource id";
        return NULL;
    }
    r = (NlRes *)nl_alloc(sizeof *r);
    r->id = res_id;
    r->p = *p;
    r->ops = ops_for(f, res_id);
    nl_map_init(&r->map);
    if (r->ops->load(r, file, size, err) != 0) {
        if (!*err)
            *err = "load failed";
        nl_res_free(r);
        return NULL;
    }
    return r;
}

void nl_res_free(NlRes *r)
{
    if (!r)
        return;
    if (r->ops && r->ops->release)
        r->ops->release(r);
    nl_arrs_release(r);
    free(r->blob);
    nl_map_free(&r->map);
    free(r);
}

NlFormat nl_res_format(const NlRes *r) { return r->ops == &nl_ops_blob ? nl_format_of_id(r->id) : r->ops->fmt; }
int nl_res_id(const NlRes *r) { return r->id; }
const NlAddrMap *nl_res_map(const NlRes *r) { return &r->map; }
size_t nl_res_file_size(const NlRes *r) { return r->size; }
u32 nl_res_n64(const NlRes *r, const void *p) { return nl_n64_of(r, p); }

size_t nl_res_serialize(const NlRes *r, u8 *out, size_t cap)
{
    return r->ops->serialize(r, out, cap, 1);
}

size_t nl_res_serialize_loaded(const NlRes *r, u8 *out, size_t cap)
{
    return r->ops->serialize(r, out, cap, 0);
}

void nl_res_coverage(const NlRes *r, NlCoverage *c)
{
    const NlObjs *o = nl_res_objs(r);
    c->total = r->size;
    c->typed = r->typed;
    c->image = o ? o->imag_size : 0;
    c->display_list = o ? (size_t)o->txld_size + o->objs_size : 0;
    c->other = r->size - r->typed - c->image - c->display_list;
    c->pointers = r->nptr;
}

int nl_res_dl_problems(const NlRes *r) { return r->dl.unresolved + r->dl.overrun; }
int nl_res_bad_pointers(const NlRes *r) { return r->bad_ptrs; }

int nl_res_slot_tables(const NlRes *r, NlSlotTables *t)
{
    memset(t, 0, sizeof *t);
    const NlObjs *o = nl_res_objs(r);
    if (!o)
        return 0;
    /* what lookup_with_output returns for each tag: the chunk's address and its +8 word, 0 / 0 when absent */
    static const char *tags[4] = { "OBHD", "TXHD", "PLHD", "PTHD" };
    u32 *ptr[4] = { &t->objs_ptr, &t->texs_ptr, &t->pals_ptr, &t->pthd_ptr };
    u32 *cnt[4] = { &t->objs_count, &t->texs_count, &t->pals_count, &t->pthd_count };
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < o->nchunks; i++)
            if (memcmp(o->chunks[i].tag, tags[k], 4) == 0) {
                *ptr[k] = nl_n64_of(r, o->chunks[i].data);
                *cnt[k] = o->chunks[i].aux;
                break;
            }
    return 1;
}
