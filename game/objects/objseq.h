/*
 * objseq — loader for recorded frame-sequence fixtures.
 *
 * Declares Reg (a physical address range and its length) and Seq (the register
 * list, frame count and frame data) and seq_load, which reads a sequence file
 * into a Seq. Used only by the test programs.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_OBJSEQ_H
#define GAMECORE_OBJSEQ_H
#include "../core/core.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct { u32 phys, len; } Reg;
typedef struct { u32 nreg, nfr; Reg* reg; u8* data; u32 frsize; u32* frnum; } Seq;

static inline int seq_load(const char* path, Seq* s)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    u8 h[12];
    if (fread(h, 1, 12, f) != 12 || (memcmp(h, "OBS1", 4) && memcmp(h, "OBS2", 4))) { fclose(f); return -1; }
    int xr = !memcmp(h, "OBS2", 4);
    s->nreg = gc_be32(h + 4); s->nfr = gc_be32(h + 8);
    s->reg = calloc(s->nreg, sizeof(Reg));
    s->frsize = 0;
    for (u32 i = 0; i < s->nreg; i++) {
        u8 b[8]; if (fread(b, 1, 8, f) != 8) { fclose(f); return -1; }
        s->reg[i].phys = gc_be32(b); s->reg[i].len = gc_be32(b + 4);
        s->frsize += s->reg[i].len;
    }
    s->data = malloc((size_t)s->frsize * s->nfr);
    s->frnum = calloc(s->nfr, sizeof(u32));
    for (u32 k = 0; k < s->nfr; k++) {
        u8 b[4]; if (fread(b, 1, 4, f) != 4) { fclose(f); return -1; }
        s->frnum[k] = gc_be32(b);
        if (fread(s->data + (size_t)k * s->frsize, 1, s->frsize, f) != s->frsize) { fclose(f); return -1; }
        if (xr && k > 0) {   /* OBS2: frame k stored XOR frame k-1 */
            u8* d = s->data + (size_t)k * s->frsize; const u8* p = d - s->frsize;
            for (u32 i = 0; i < s->frsize; i++) d[i] ^= p[i];
        }
    }
    fclose(f);
    return 0;
}

static inline void seq_apply(const Seq* s, u32 k)
{
    const u8* d = s->data + (size_t)k * s->frsize;
    for (u32 i = 0; i < s->nreg; i++) { gc_write(GC_KSEG0(s->reg[i].phys), d, s->reg[i].len); d += s->reg[i].len; }
}

/* frame word lookup: returns pointer to big-endian word in frame k or NULL */
static inline const u8* seq_word(const Seq* s, u32 k, u32 addr)
{
    u32 ph = GC_PHYS(addr);
    const u8* d = s->data + (size_t)k * s->frsize;
    for (u32 i = 0; i < s->nreg; i++) {
        if (ph >= s->reg[i].phys && ph + 4 <= s->reg[i].phys + s->reg[i].len)
            return d + (ph - s->reg[i].phys);
        d += s->reg[i].len;
    }
    return NULL;
}

#endif
