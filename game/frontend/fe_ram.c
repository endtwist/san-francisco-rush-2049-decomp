/*
 * fe_ram — implementation of the RDRAM mirror.
 *
 * fe_mem_new and fe_mem_free allocate and release a mirror (8 MB plus the virtual stack, stack pointer at FE_STACK_TOP), fe_mem_select picks the active one, fe_mem_copy copies one mirror into another,
 * fe_mem_load_dump loads a de-swapped RDRAM dump and fe_mem_load_slice loads a file at an address.
 *
 * ROM: none (C helper)
 */
#include "fe_ram.h"
#include <stdio.h>
#include <stdlib.h>

static FeMem fe_default_mem_storage;
static u8 *fe_default_rdram;
FeMem *fe_mem = &fe_default_mem_storage;

FeMem *fe_mem_new(void)
{
    FeMem *m = (FeMem *)calloc(1, sizeof(FeMem));
    if (!m) return 0;
    m->rdram = (u8 *)calloc(1, FE_RDRAM_SIZE);
    if (!m->rdram) { free(m); return 0; }
    m->sp = FE_STACK_TOP;
    return m;
}

void fe_mem_free(FeMem *m)
{
    if (!m) return;
    if (m == fe_mem) fe_mem = &fe_default_mem_storage;
    free(m->rdram);
    free(m);
}

void fe_mem_select(FeMem *m)
{
    if (m) { fe_mem = m; return; }
    if (!fe_default_rdram) {
        fe_default_rdram = (u8 *)calloc(1, FE_RDRAM_SIZE);
        fe_default_mem_storage.rdram = fe_default_rdram;
        fe_default_mem_storage.sp = FE_STACK_TOP;
    }
    fe_mem = &fe_default_mem_storage;
}

void fe_mem_copy(FeMem *dst, const FeMem *src)
{
    memcpy(dst->rdram, src->rdram, FE_RDRAM_SIZE);
    memcpy(dst->stack, src->stack, FE_STACK_SIZE);
    dst->sp = src->sp;
    dst->bad_access = 0;
}

int fe_mem_load_dump(FeMem *m, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    size_t n = fread(m->rdram, 1, FE_RDRAM_SIZE, f);
    fclose(f);
    if (n != FE_RDRAM_SIZE) return -2;
    const u8 *g = &m->rdram[0x38A3E0];
    int swapped;
    if (g[0] == 0xFE && g[1] == 0xDC && g[2] == 0xBA && g[3] == 0x98) swapped = 0;
    else if (g[3] == 0xFE && g[2] == 0xDC && g[1] == 0xBA && g[0] == 0x98) swapped = 1;
    else swapped = (m->rdram[0x403] & 0xFC) == 0x3C;   /* lui at 0x80000400, reversed */
    if (swapped) {
        for (u32 i = 0; i < FE_RDRAM_SIZE; i += 4) {
            u8 *p = &m->rdram[i], t;
            t = p[0]; p[0] = p[3]; p[3] = t;
            t = p[1]; p[1] = p[2]; p[2] = t;
        }
    }
    m->sp = FE_STACK_TOP;
    return swapped;
}

int fe_mem_load_slice(FeMem *m, u32 addr, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    u32 off = addr - 0x80000000u;
    size_t n = fread(&m->rdram[off], 1, FE_RDRAM_SIZE - off, f);
    fclose(f);
    return (int)n;
}
