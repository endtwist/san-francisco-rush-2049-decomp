/*
 * nat_res.c -- the native loaders on the native heap (nat_res.h).
 */
#include "native/nat_res.h"
#include <stdlib.h>

struct NatRes {
    NlRes *res;
    void *block;            /* the payload of the heap block the resource is loaded at (an arena place) */
    u32 size;
    int nforeign;
    void **hosts;           /* foreign registrations to undo */
};

NatRes *nat_res_load(Heap *heap, int res_id, const unsigned char *file, size_t size, u32 flags, int mirror, const char **err)
{
    Heap *h = heap != NULL ? heap : nat_heap_default();
    u32 base = nat_heap_alloc(h, (u32)size);             /* heap_alloc (nat_heap.c's own): the original's address of the payload, the loader's base value */
    void *block = nat_heap_place(h, base - h->origin);
    NlLoadParams p = { .base = base, .flags = flags, .mirror = mirror, .first = 1 };   /* the loader lays the resource out at the original's address */
    NlRes *res = nl_res_load(res_id, file, size, &p, err);
    if (!res) {
        nat_heap_free(block, 0);
        return NULL;
    }
    NatRes *r = calloc(1, sizeof *r);
    r->res = res;
    r->block = block;
    r->size = (u32)size;
    const NlAddrMap *m = nl_res_map(res);
    r->hosts = malloc((size_t)(m->n ? m->n : 1) * sizeof(void *));
    for (int i = 0; i < m->n; i++) {
        const NlMapEnt *e = &m->e[i];
        nat_foreign_add(e->n64, e->size, e->host, e->host_size, e->elem_n64, e->elem_host, e->what);
        r->hosts[r->nforeign++] = e->host;
    }
    return r;
}

NlRes *nat_res_get(const NatRes *r) { return r->res; }
void *nat_res_block(const NatRes *r) { return r->block; }

void nat_res_release(NatRes *r)
{
    if (!r) return;
    for (int i = 0; i < r->nforeign; i++) nat_foreign_remove(r->hosts[i]);
    nl_res_free(r->res);
    nat_heap_free(r->block, 0);
    free(r->hosts);
    free(r);
}
