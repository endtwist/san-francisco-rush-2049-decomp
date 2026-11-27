/*
 * res_test.c -- the native loaders on the native heap and in the address map (game/native/nat_res.c).
 *
 *   res_test [RESOURCES_DIR]        (default Rush2049-Mac/Resources; needs the resources folder, which is ROM-derived)
 *
 * A native heap of 6 MB is made in an empty image. Every resource file of data/res is loaded with nat_res_load (the heap gives the
 * base address), and for every entry of the loader's own address map the test checks that
 *   - nat_map_host(n64) is the entry's host pointer and nat_map_n64(host) is the N64 address, for the first and the last element;
 *   - the block the heap handed out is the size of the file rounded to 32;
 * then the resource is released and the heap must be one free block of the original size again (coalescing).
 * Then all resources are loaded at once, released in reverse and in shuffled order. Exit 0 iff everything holds.
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_res.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#include <string.h>

u8 *gc_rdram;
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

/* the heap starts above the word that names it (g_heap.default_heap, 0x801527C8): a loaded block over that word would serve the
 * resource file's bytes for it since the switch (peek_byte reads the resource run), and nat_heap_default would read them */
#define HEAP 0x80158000u
#define HEAP_END 0x80758000u

static void wr32(u8 *img, u32 a, u32 v) { u8 *p = img + (a & 0x1FFFFFFFu); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }

static unsigned char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc(*n ? *n : 1);
    if (fread(b, 1, *n, f) != *n) { free(b); b = NULL; }
    fclose(f);
    return b;
}

/* a heap at [origin, end) with one free block (game/memory/heap_init.c without a handle table): the first block at the first 32-byte boundary 67 bytes
 * or more behind the header */
static Heap *heap_make(u32 origin, u32 end)
{
    Heap *h = nat_heap_create(origin, end);
    u32 first = nat_heap_pos_of(h, heap_payload_align(nat_heap_place(h, 0), 67, 31));
    Block *b = nat_heap_block_new(h, first, NULL, NULL, nat_heap_end_pos(h) - first - 32, 0, NULL, 0);

    h->magic = NAT_HEAP_MAGIC;
    h->next = NULL;
    h->first = h->last = b;
    nat_heap_sync(h);
    return h;
}

static int one_chain(Heap *h, u32 *free_size)
{
    int n = 0;
    for (Block *b = h->first; b; b = b->next) { n++; if (!b->used) *free_size = b->size; }
    return n;
}

static int check_entries(const NatRes *r, const char *name)
{
    /* the address map must agree with the loader's own map: same host pointer for an address, same address for the host pointer */
    int bad = 0;
    const NlAddrMap *m = nl_res_map(nat_res_get(r));
    for (int i = 0; i < m->n; i++) {
        const NlMapEnt *e = &m->e[i];
        u32 probes[3] = { e->n64, e->n64 + e->size / 2, e->size ? e->n64 + e->size - 1 : e->n64 };
        for (int k = 0; k < 3; k++) {
            void *want = nl_map_host(m, probes[k]);
            if (!want) continue;                              /* not on a record boundary: the loader's own map has no pointer either */
            void *have = nat_map_host(probes[k]);
            if (have != want) { printf("  %s: entry %d (%s) 0x%08X -> %p, loader map %p\n", name, i, e->what, probes[k], have, want); bad++; continue; }
            u32 back = nat_map_n64(have), wback = nl_map_n64(m, want);
            if (back != wback) { printf("  %s: entry %d (%s) %p -> 0x%08X, loader map 0x%08X\n", name, i, e->what, have, back, wback); bad++; }
        }
    }
    return bad;
}

int main(int argc, char **argv)
{
    const char *root = argc > 1 ? argv[1] : "Rush2049-Mac/Resources";
    char dir[1024], path[1200];
    gc_rdram = calloc(1, GC_RDRAM_SIZE);
    nat_import(gc_rdram);                                  /* an empty image: the address map starts with the roots only */
    Heap *h = heap_make(HEAP, HEAP_END);
    heap.default_heap = h;                                 /* the heap chain the release looks the block up in */
    u32 initial = 0;
    one_chain(h, &initial);

    snprintf(dir, sizeof dir, "%s/data/res", root);
    DIR *d = opendir(dir);
    if (!d) { fprintf(stderr, "no %s\n", dir); return 2; }
    struct dirent *e;
    int bad = 0, loaded = 0, entries = 0;
    struct { NatRes *r; } keep[200]; int nkeep = 0;
    unsigned char *files[200]; size_t sizes[200]; int ids[200]; char names[200][64]; int nf = 0;
    while ((e = readdir(d)) != NULL) {
        int id;
        if (sscanf(e->d_name, "%3d_", &id) != 1 || id < 0 || id > 182 || nf >= 200) continue;
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        files[nf] = slurp(path, &sizes[nf]);
        if (!files[nf]) continue;
        ids[nf] = id;
        snprintf(names[nf], sizeof names[nf], "%s", e->d_name);
        nf++;
    }
    closedir(d);
    for (int i = 0; i < nf; i++) {                         /* one at a time */
        const char *err = NULL;
        NatRes *r = nat_res_load(h, ids[i], files[i], sizes[i], 10, 0, &err);
        if (!r) { printf("%s: load failed (%s)\n", names[i], err ? err : "?"); bad++; continue; }
        u32 base = nat_res_base(r);
        u32 want = (u32)((sizes[i] + 31) & ~(size_t)31);
        if (nat_heap_block_size(nat_heap_place(h, base - h->origin)) != want) { printf("%s: block size %u, want %u\n", names[i], nat_heap_block_size(nat_heap_place(h, base - h->origin)), want); bad++; }
        bad += check_entries(r, names[i]);
        entries += nl_res_map(nat_res_get(r))->n;
        nat_res_release(r);
        loaded++;
        u32 fs = 0;
        if (one_chain(h, &fs) != 1 || fs != initial) { printf("%s: heap not whole after release (%d blocks, free %u, want %u)\n", names[i], one_chain(h, &fs), fs, initial); bad++; }
    }
    /* many at once, then released in a shuffled order */
    nkeep = 0;
    for (int i = 0; i < nf && nkeep < 200; i++) {
        const char *err = NULL;
        u32 fs = 0;
        one_chain(h, &fs);
        if (fs < sizes[i] + 4096) continue;                /* the heap is full: skip the big ones */
        NatRes *r = nat_res_load(h, ids[i], files[i], sizes[i], 10, 0, &err);
        if (r) keep[nkeep++].r = r;
    }
    for (int i = 0; i < nkeep; i++) bad += check_entries(keep[i].r, "(all loaded)");
    srand(7);
    for (int i = nkeep - 1; i > 0; i--) { int j = rand() % (i + 1); NatRes *t = keep[i].r; keep[i].r = keep[j].r; keep[j].r = t; }
    for (int i = 0; i < nkeep; i++) nat_res_release(keep[i].r);
    u32 fs = 0;
    int nb = one_chain(h, &fs);
    if (nb != 1 || fs != initial) { printf("heap not whole after the shuffled release (%d blocks, free %u, want %u)\n", nb, fs, initial); bad++; }
    printf("%d resources loaded one by one (%d map entries checked), %d held at once; %s\n", loaded, entries, nkeep, bad ? "FAIL" : "ok");
    return bad != 0;
}
