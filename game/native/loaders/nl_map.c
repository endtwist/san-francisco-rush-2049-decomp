/*
 * nl_map.c -- the address map of the native loaders (see nl_core.h).
 */
#include "nl_core.h"
#include <stdlib.h>

void nl_map_init(NlAddrMap *m)
{
    m->e = NULL;
    m->n = m->cap = 0;
}

void nl_map_free(NlAddrMap *m)
{
    free(m->e);
    nl_map_init(m);
}

static NlMapEnt *slot(NlAddrMap *m)
{
    if (m->n == m->cap) {
        int cap = m->cap ? m->cap * 2 : 16;
        NlMapEnt *e = (NlMapEnt *)realloc(m->e, (size_t)cap * sizeof *e);
        if (!e)
            return NULL;
        m->e = e;
        m->cap = cap;
    }
    return &m->e[m->n++];
}

int nl_map_add(NlAddrMap *m, u32 n64, u32 size, void *host, const char *what)
{
    NlMapEnt *e = slot(m);
    if (!e)
        return -1;
    e->n64 = n64;
    e->size = size;
    e->host = host;
    e->host_size = size;
    e->elem_n64 = e->elem_host = 0;
    e->what = what;
    return 0;
}

int nl_map_add_array(NlAddrMap *m, u32 n64, u32 elem_n64, void *host, u32 elem_host, u32 count, const char *what)
{
    NlMapEnt *e = slot(m);
    if (!e)
        return -1;
    e->n64 = n64;
    e->size = elem_n64 * count;
    e->host = host;
    e->host_size = elem_host * count;
    e->elem_n64 = elem_n64;
    e->elem_host = elem_host;
    e->what = what;
    return 0;
}

/* The console memory is below 16 MB: the low 24 bits identify an address whether it is written 0x8xxxxxxx,
 * 0xAxxxxxxx or as the 24-bit form the display lists carry. */
#define KEY(a) ((a) & 0x00FFFFFFu)

const NlMapEnt *nl_map_find_n64(const NlAddrMap *m, u32 n64)
{
    const NlMapEnt *best = NULL;
    u32 a = KEY(n64);
    for (int i = 0; i < m->n; i++) {
        const NlMapEnt *e = &m->e[i];
        u32 lo = KEY(e->n64);
        if (a >= lo && (a - lo < e->size || (e->size == 0 && a == lo)) && (!best || e->size < best->size))
            best = e;
    }
    return best;
}

const NlMapEnt *nl_map_find_host(const NlAddrMap *m, const void *host)
{
    const NlMapEnt *best = NULL;
    const u8 *p = (const u8 *)host;
    for (int i = 0; i < m->n; i++) {
        const NlMapEnt *e = &m->e[i];
        const u8 *lo = (const u8 *)e->host;
        if (p >= lo && ((size_t)(p - lo) < e->host_size || (e->host_size == 0 && p == lo)) &&
            (!best || e->host_size < best->host_size))
            best = e;
    }
    return best;
}

void *nl_map_host(const NlAddrMap *m, u32 n64)
{
    const NlMapEnt *e = nl_map_find_n64(m, n64);
    if (!e)
        return NULL;
    u32 d = KEY(n64) - KEY(e->n64);
    if (!e->elem_n64)
        return (u8 *)e->host + d;
    if (d % e->elem_n64)
        return NULL;
    return (u8 *)e->host + (size_t)(d / e->elem_n64) * e->elem_host;
}

u32 nl_map_n64(const NlAddrMap *m, const void *host)
{
    const NlMapEnt *e = nl_map_find_host(m, host);
    if (!e)
        return 0;
    size_t d = (size_t)((const u8 *)host - (const u8 *)e->host);
    if (!e->elem_n64)
        return e->n64 + (u32)d;
    if (d % e->elem_host)
        return 0;
    return e->n64 + (u32)(d / e->elem_host) * e->elem_n64;
}
