/*
 * res.c -- the native loaders on the native heap (res.h).
 */
#include "native/res.h"
#include <stdlib.h>

struct LoaderRes {
    NlRes *res;
    void *block;            /* the payload of the heap block the resource is loaded at (an arena place) */
    u32 size;
    int nforeign;
    void **hosts;           /* foreign registrations to undo */
};

LoaderRes *loader_res_load(Heap *heap, int res_id, const unsigned char *file, size_t size, u32 flags, int mirror, const char **err)
{
    Heap *h = heap != NULL ? heap : heap_default();
    u32 base = heap_alloc_addr(h, (u32)size);             /* heap_alloc (heap.c's own): the original's address of the payload, the loader's base value */
    void *block = heap_place(h, base - h->origin);
    NlLoadParams p = { .base = base, .flags = flags, .mirror = mirror, .first = 1 };   /* the loader lays the resource out at the original's address */
    NlRes *res = nl_res_load(res_id, file, size, &p, err);
    if (!res) {
        heap_free_payload(block, 0);
        return NULL;
    }
    LoaderRes *r = calloc(1, sizeof *r);
    r->res = res;
    r->block = block;
    r->size = (u32)size;
    const NlAddrMap *m = nl_res_map(res);
    r->hosts = malloc((size_t)(m->n ? m->n : 1) * sizeof(void *));
    for (int i = 0; i < m->n; i++) {
        const NlMapEnt *e = &m->e[i];
        foreign_add(e->n64, e->size, e->host, e->host_size, e->elem_n64, e->elem_host, e->what);
        r->hosts[r->nforeign++] = e->host;
    }
    return r;
}

NlRes *loader_res_get(const LoaderRes *r) { return r->res; }
void *loader_res_block(const LoaderRes *r) { return r->block; }

void loader_res_release(LoaderRes *r)
{
    if (!r) return;
    for (int i = 0; i < r->nforeign; i++) foreign_remove(r->hosts[i]);
    nl_res_free(r->res);
    heap_free_payload(r->block, 0);
    free(r->hosts);
    free(r);
}
