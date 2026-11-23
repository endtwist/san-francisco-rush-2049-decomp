/*
 * nat_res.c -- the native loaders on the native heap (nat_res.h).
 */
#include "native/nat_res.h"
#include <stdlib.h>

struct NatRes {
    NlRes *res;
    u32 base;
    u32 size;
    int nforeign;
    void **hosts;           /* foreign registrations to undo */
};

NatRes *nat_res_load(Heap *heap, int res_id, const unsigned char *file, size_t size, u32 flags, int mirror, const char **err)
{
    u32 base = nat_heap_alloc(heap, (u32)size);
    NlLoadParams p = { .base = base, .flags = flags, .mirror = mirror, .first = 1 };
    NlRes *res = nl_res_load(res_id, file, size, &p, err);
    if (!res) {
        nat_heap_free(nat_map_host(base), 0);
        return NULL;
    }
    NatRes *r = calloc(1, sizeof *r);
    r->res = res;
    r->base = base;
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
u32 nat_res_base(const NatRes *r) { return r->base; }

void nat_res_release(NatRes *r)
{
    if (!r) return;
    for (int i = 0; i < r->nforeign; i++) nat_foreign_remove(r->hosts[i]);
    nl_res_free(r->res);
    nat_heap_free(nat_map_host(r->base), 0);
    free(r->hosts);
    free(r);
}
