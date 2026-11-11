/* covhook.c — call-entry counter for the cov10 reach map (docs/079).
 * Compiled INTO a private copy of harness/m64core-dbg (see patch_core.py). Every taken
 * JAL/JALR/BxxAL (link register != $zero) counts its target as a CALL; every taken J
 * counts its target as a JUMP (tail-call candidate; post-processing keeps only targets
 * that are function starts in tools/plan/inventory/functions.csv).
 * Targets in the overlay window 0x8038A400..0x803C0000 (ovl1 menus / ovl2 battle HUD,
 * same vram) are keyed by the RDRAM word at 0x8038A400 at call time (overlay signature),
 * resolved to ovl1/ovl2 offline.
 * Exported: cov_dump(path) writes "kind addr sig count" lines and resets nothing;
 *           cov_reset() zeroes all counters. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "device/r4300/r4300_core.h"
#include "device/rdram/rdram.h"

#define COV_BASE 0x80000000u
#define COV_WORDS (0x400000u >> 2)
#define OVL_LO 0x8038A400u
#define OVL_HI 0x803C0000u
#define OVL_SLOTS 65536

static uint32_t cov_calls[COV_WORDS];
static uint32_t cov_jumps[COV_WORDS];
struct ovl_ent { uint32_t addr, sig, kind, count; };
static struct ovl_ent ovl_tab[OVL_SLOTS];

static void ovl_hit(struct r4300_core *r4300, uint32_t t, uint32_t kind)
{
    uint32_t sig = 0;
    if (r4300->rdram && r4300->rdram->dram) sig = r4300->rdram->dram[(OVL_LO & 0x7FFFFFu) >> 2];
    uint32_t h = ((t >> 2) * 2654435761u ^ sig * 40503u ^ kind) & (OVL_SLOTS - 1);
    for (unsigned i = 0; i < OVL_SLOTS; i++) {
        struct ovl_ent *e = &ovl_tab[(h + i) & (OVL_SLOTS - 1)];
        if (e->count == 0) { e->addr = t; e->sig = sig; e->kind = kind; e->count = 1; return; }
        if (e->addr == t && e->sig == sig && e->kind == kind) { e->count++; return; }
    }
}

void cov_hit(struct r4300_core *r4300, uint32_t target, int is_call)
{
    if (is_call < 0) return;
    uint32_t t = target;
    if ((t & 0xE0000000u) == 0xA0000000u) t = (t & 0x1FFFFFFFu) | 0x80000000u; /* KSEG1 -> KSEG0 */
    if (t < COV_BASE || t >= COV_BASE + 0x400000u) return;
    if (t >= OVL_LO && t < OVL_HI) { ovl_hit(r4300, t, is_call ? 1 : 2); return; }
    if (is_call) cov_calls[(t - COV_BASE) >> 2]++; else cov_jumps[(t - COV_BASE) >> 2]++;
}

__attribute__((visibility("default"))) int cov_dump(const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "# kind addr sig count\n");
    for (uint32_t i = 0; i < COV_WORDS; i++) {
        if (cov_calls[i]) fprintf(f, "C %08X 0 %u\n", COV_BASE + (i << 2), cov_calls[i]);
        if (cov_jumps[i]) fprintf(f, "J %08X 0 %u\n", COV_BASE + (i << 2), cov_jumps[i]);
    }
    for (unsigned i = 0; i < OVL_SLOTS; i++)
        if (ovl_tab[i].count)
            fprintf(f, "%c %08X %08X %u\n", ovl_tab[i].kind == 1 ? 'C' : 'J', ovl_tab[i].addr, ovl_tab[i].sig, ovl_tab[i].count);
    fclose(f);
    return 0;
}

__attribute__((visibility("default"))) void cov_reset(void)
{
    memset(cov_calls, 0, sizeof cov_calls);
    memset(cov_jumps, 0, sizeof cov_jumps);
    memset(ovl_tab, 0, sizeof ovl_tab);
}
