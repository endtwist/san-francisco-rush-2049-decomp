/* caphook.c — harvest10 function-entry capture (docs/080). Compiled INTO a private copy of
 * harness/m64core-dbg next to the cov10 call counter (tools/coverage/emu/covhook.c), by
 * tools/harvest/emu/patch_cap.py. Two hooks in DECLARE_JUMP of the interpreters:
 *   cap_post()   after the delay slot of every TAKEN jump: for calls (link) and plain J (tail
 *                calls) the register file is exactly the callee's entry state; for JR it ends
 *                a tracked activation (target == its return address, sp back to the entry sp);
 *   cap_branch() every conditional branch (B*) while an activation is tracked: the outcome
 *                (taken / fell through) if the branch lies in the tracked function's own code.
 *
 * Targets file (cap_init), one per line ('#' comments):
 *   ADDR NAME MAX [SIZE [WANT [FLAGS]]]
 * Two kinds of capture, both written as OUTDIR/<NAME>_<k>.bin.gz (8 MB RDRAM at entry,
 * big-endian, as the oracle's entry lines read it) + OUTDIR/<NAME>_<k>.regs ("rN hex64" x32,
 * "fN hex32" x32, hi, lo: only keys the oracle parses), one manifest.tsv row each:
 *   name addr k hit ra sp frame phase pokes why
 * 1. spread (live, no snapshot), at most MAX per session, deterministic:
 *    - the first entry from each new call site (ra), for up to ceil(MAX/2) captures;
 *    - the first entry in each script phase (frontend, load, race, pause, ...) not captured yet;
 *    - else the first entry >= HARVEST_CAP_GAP frames (default 600) after the previous capture;
 *    - rarely entered targets (< 4096 entries): entries 8, 64, 512 if >= 30 frames apart.
 * 2. guided (needs SIZE): one sampled activation per target per HARVEST_SNAP_EVERY frames
 *    (default 1; the k-th entry of the frame, k varying with the frame) is SNAPSHOT at entry
 *    (RDRAM + registers) and followed to its return. It is written (up to HARVEST_GUIDED,
 *    default 6, per target and session) if, in the function's own code, it took
 *      - a branch outcome in WANT (comma list PC:t|f|x, x = either; "-" = every outcome not
 *        yet seen in this session), or
 *      - FLAGS has 'e' and it is the first activation that changed RDRAM outside its stack, or
 *      - FLAGS has 'r' and it returned a v0/f0 not seen before (first 3 distinct).
 * Poked bytes (cap_poke, from the script's poke commands) are preconditions, never evidence:
 * the manifest lists them per capture and the case feeder turns them into ignore=. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <zlib.h>
#include "device/r4300/r4300_core.h"
#include "device/rdram/rdram.h"

#define CAP_BASE 0x80000000u
#define CAP_WORDS (0x400000u >> 2)
#define MAXT 1024
#define MAXRA 64
#define MAXPH 16
#define MAXRET 4
static uint8_t cap_armed[CAP_WORDS >> 3];
struct tgt {
    uint32_t addr, size; char name[80]; int max, caps, caps_ra, nra, nph, guided, flags; uint64_t hits, next; unsigned last_frame;
    uint32_t ra[MAXRA]; char ph[MAXPH][32];
    uint8_t *want;          /* per instruction: bit0 want taken, bit1 want fall-through (NULL: any new) */
    uint8_t *seen;          /* per instruction: outcomes seen in this session (guided runs) */
    int effect_done, nret; uint64_t rets[MAXRET];
    unsigned snap_frame, frame_calls, prev_frame_calls, frame_of_calls;
};
static struct tgt T[MAXT];
static int NT;
static char cap_out[1024], cap_phase_name[128] = "boot", cap_pokes[1024];
static unsigned cap_frame_no, cap_gap = 600, snap_every = 1;
static int guided_max = 6;
static FILE *cap_man;
static uint8_t cap_buf[0x800000];
/* the tracked activation (one at a time) */
__attribute__((visibility("default"))) int cap_tracking;
static struct tgt *trk;
static uint32_t trk_ra, trk_sp, trk_regs_ok; static unsigned trk_frame; static uint64_t trk_hit;
static int trk_new;
static uint32_t snap_ram[0x200000]; static int64_t snap_r[32]; static uint32_t snap_f[32]; static int64_t snap_hi, snap_lo;

static void set_out(uint8_t *w, uint32_t pc, int bits, struct tgt *t)
{
    if (pc < t->addr || pc >= t->addr + t->size) return;
    w[(pc - t->addr) >> 2] |= (uint8_t)bits;
}

__attribute__((visibility("default"))) int cap_init(const char *targets, const char *outdir)
{
    FILE *f = fopen(targets, "r");
    if (!f) return -1;
    snprintf(cap_out, sizeof cap_out, "%s", outdir);
    if (getenv("HARVEST_CAP_GAP")) cap_gap = (unsigned)strtoul(getenv("HARVEST_CAP_GAP"), 0, 0);
    if (getenv("HARVEST_SNAP_EVERY")) snap_every = (unsigned)strtoul(getenv("HARVEST_SNAP_EVERY"), 0, 0);
    if (getenv("HARVEST_GUIDED")) guided_max = atoi(getenv("HARVEST_GUIDED"));
    if (snap_every == 0) snap_every = 1;
    static char l[65536];
    while (fgets(l, sizeof l, f) && NT < MAXT) {
        unsigned a, sz = 0; char n[80], want[60000] = "-", flags[16] = "-"; int m = 4;
        if (l[0] == '#' || sscanf(l, "%x %79s %d %u %59999s %15s", &a, n, &m, &sz, want, flags) < 2) continue;
        if (a < CAP_BASE || a >= CAP_BASE + 0x400000u) continue;
        struct tgt *t = &T[NT++];
        memset(t, 0, sizeof *t);
        t->addr = a; snprintf(t->name, sizeof t->name, "%s", n); t->max = m; t->next = 8; t->size = sz;
        t->flags = (strchr(flags, 'e') ? 1 : 0) | (strchr(flags, 'r') ? 2 : 0);
        if (sz) {
            t->seen = calloc(sz / 4 + 1, 1);
            if (strcmp(want, "-")) {
                t->want = calloc(sz / 4 + 1, 1);
                for (char *s = strtok(want, ","); s; s = strtok(NULL, ",")) {
                    unsigned pc; char k = 'x';
                    if (sscanf(s, "%x:%c", &pc, &k) >= 1) set_out(t->want, pc, k == 't' ? 1 : k == 'f' ? 2 : 3, t);
                }
            }
        }
        uint32_t w = (a - CAP_BASE) >> 2; cap_armed[w >> 3] |= (uint8_t)(1u << (w & 7));
    }
    fclose(f);
    char p[1100]; snprintf(p, sizeof p, "%s/manifest.tsv", cap_out);
    cap_man = fopen(p, "w");
    if (cap_man) { fprintf(cap_man, "name\taddr\tk\thit\tra\tsp\tframe\tphase\tpokes\twhy\n"); fflush(cap_man); }
    return NT;
}
__attribute__((visibility("default"))) void cap_frame(unsigned f) { cap_frame_no = f; }
__attribute__((visibility("default"))) void cap_phase(const char *p) { snprintf(cap_phase_name, sizeof cap_phase_name, "%s", p); }
__attribute__((visibility("default"))) void cap_poke(uint32_t addr, uint32_t len)
{
    size_t n = strlen(cap_pokes);
    if (n + 24 < sizeof cap_pokes) snprintf(cap_pokes + n, sizeof cap_pokes - n, "%s%08X:%u", n ? "," : "", addr, len);
}

/* write RAM (host words) + registers as capture k of t */
static void cap_emit(struct tgt *t, const uint32_t *rd, const int64_t *r, const uint32_t *fr, int64_t hi, int64_t lo,
                     uint32_t ra, uint64_t hit, unsigned frame, const char *why)
{
    char p[1200];
    for (uint32_t i = 0; i < 0x200000; i++) {
        uint32_t w = rd[i];
        cap_buf[4*i] = (uint8_t)(w >> 24); cap_buf[4*i+1] = (uint8_t)(w >> 16); cap_buf[4*i+2] = (uint8_t)(w >> 8); cap_buf[4*i+3] = (uint8_t)w;
    }
    snprintf(p, sizeof p, "%s/%s_%d.bin.gz", cap_out, t->name, t->caps);
    gzFile g = gzopen(p, "wb1"); if (!g) return;
    gzwrite(g, cap_buf, 0x800000); gzclose(g);
    snprintf(p, sizeof p, "%s/%s_%d.regs", cap_out, t->name, t->caps);
    FILE *f = fopen(p, "w"); if (!f) return;
    for (int i = 0; i < 32; i++) fprintf(f, "r%d %016llx\n", i, (unsigned long long)r[i]);
    for (int i = 0; i < 32; i++) fprintf(f, "f%d %08x\n", i, fr[i]);
    fprintf(f, "hi %016llx\nlo %016llx\n", (unsigned long long)hi, (unsigned long long)lo);
    fclose(f);
    if (cap_man) {
        fprintf(cap_man, "%s\t%08X\t%d\t%llu\t%08X\t%08X\t%u\t%s\t%s\t%s\n", t->name, t->addr, t->caps, (unsigned long long)hit,
                ra, (uint32_t)r[29], frame, cap_phase_name, cap_pokes[0] ? cap_pokes : "-", why);
        fflush(cap_man);
    }
    t->caps++;
}

static void live_regs(struct r4300_core *r4300, uint32_t *fr)
{
    float **fs = r4300_cp1_regs_simple(&r4300->cp1);
    for (int i = 0; i < 32; i++) memcpy(&fr[i], fs[i], 4);
}

void cap_branch(struct r4300_core *r4300, uint32_t pc, int taken)
{
    (void)r4300;
    struct tgt *t = trk;
    if (!t || pc < t->addr || pc >= t->addr + t->size) return;
    uint32_t k = (pc - t->addr) >> 2;
    uint8_t b = taken ? 1 : 2;
    if (t->seen[k] & b) return;
    t->seen[k] |= b;
    if (!t->want || (t->want[k] & b)) trk_new = 1;
}

static void activation_end(struct r4300_core *r4300)
{
    struct tgt *t = trk;
    trk = NULL; cap_tracking = 0;
    if (t->guided >= guided_max) return;
    char why[96] = "";
    if (trk_new) snprintf(why, sizeof why, "guided:branch");
    if (!why[0] && (t->flags & 1) && !t->effect_done) {
        const uint32_t *rd = r4300->rdram->dram;
        uint32_t lo = (trk_sp & 0x7FFFFF) > 0x4000 ? ((trk_sp & 0x7FFFFF) - 0x4000) >> 2 : 0, hi = ((trk_sp & 0x7FFFFF) + 0x100) >> 2;
        for (uint32_t i = 0; i < 0x200000; i++) {
            if (i >= lo && i < hi) continue;
            if (rd[i] != snap_ram[i]) { snprintf(why, sizeof why, "guided:effect"); t->effect_done = 1; break; }
        }
    }
    if (!why[0] && (t->flags & 2)) {
        float **fs = r4300_cp1_regs_simple(&r4300->cp1); uint32_t f0; memcpy(&f0, fs[0], 4);
        uint64_t v = (uint64_t)(uint32_t)r4300_regs(r4300)[2] << 32 | f0;
        int seen = 0;
        for (int i = 0; i < t->nret; i++) if (t->rets[i] == v) seen = 1;
        if (!seen && t->nret < MAXRET) { t->rets[t->nret++] = v; if (t->nret > 1) snprintf(why, sizeof why, "guided:return"); }
    }
    if (!why[0]) return;
    t->guided++;
    cap_emit(t, snap_ram, snap_r, snap_f, snap_hi, snap_lo, trk_ra, trk_hit, trk_frame, why);
}

void cap_post(struct r4300_core *r4300, uint32_t target, int kind)
{
    uint32_t t = target;
    if ((t & 0xE0000000u) == 0xA0000000u) t = (t & 0x1FFFFFFFu) | 0x80000000u;
    if (trk) {
        if (kind < 0 && t == trk_ra && (uint32_t)r4300_regs(r4300)[29] == trk_sp) { activation_end(r4300); return; }
        if (cap_frame_no > trk_frame + 2) { trk = NULL; cap_tracking = 0; }   /* lost (thread switch, longjmp) */
    }
    if (kind < 0) return;   /* only calls (link) and plain J (tail calls) are entries */
    if (t < CAP_BASE || t >= CAP_BASE + 0x400000u) return;
    uint32_t w = (t - CAP_BASE) >> 2;
    if (!(cap_armed[w >> 3] & (1u << (w & 7)))) return;
    for (int i = 0; i < NT; i++) {
        struct tgt *g = &T[i];
        if (g->addr != t) continue;
        g->hits++;
        uint32_t ra = (uint32_t)r4300_regs(r4300)[31];
        /* per-frame call counting for the guided sample position */
        if (g->frame_of_calls != cap_frame_no) { g->prev_frame_calls = g->frame_calls; g->frame_calls = 0; g->frame_of_calls = cap_frame_no; }
        unsigned kth = g->frame_calls++;
        /* 1. spread captures (live state) */
        if (g->caps < g->max + g->guided) {
            int newra = 1, newph = 1, take = 0;
            for (int k = 0; k < g->nra; k++) if (g->ra[k] == ra) { newra = 0; break; }
            if (newra && g->nra < MAXRA) g->ra[g->nra++] = ra;
            for (int k = 0; k < g->nph; k++) if (!strcmp(g->ph[k], cap_phase_name)) { newph = 0; break; }
            int spread = g->caps - g->guided;
            if (spread < g->max) {
                if (newra && g->caps_ra < (g->max + 1) / 2) { take = 1; g->caps_ra++; }
                else if (newph) take = 1;
                else if (spread && cap_frame_no >= g->last_frame + cap_gap) take = 1;
                else if (g->hits >= g->next && g->hits < 4096 && cap_frame_no >= g->last_frame + 30) take = 1;
            }
            while (g->hits >= g->next) g->next *= 8;
            if (take) {
                if (newph && g->nph < MAXPH) snprintf(g->ph[g->nph++], 32, "%s", cap_phase_name);
                g->last_frame = cap_frame_no;
                uint32_t fr[32]; live_regs(r4300, fr);
                cap_emit(g, r4300->rdram->dram, r4300_regs(r4300), fr, *r4300_mult_hi(r4300), *r4300_mult_lo(r4300),
                         ra, g->hits, cap_frame_no, newra ? "spread:callsite" : newph ? "spread:phase" : "spread:time");
            }
        }
        /* 2. guided: snapshot one sampled activation and follow it */
        if (!trk && g->size && g->guided < guided_max && cap_frame_no % snap_every == 0 && g->snap_frame != cap_frame_no) {
            unsigned n = g->prev_frame_calls ? g->prev_frame_calls : 1;
            unsigned want_k = (cap_frame_no * 2654435761u >> 7) % n;
            if (kth >= want_k) {
                g->snap_frame = cap_frame_no;
                memcpy(snap_ram, r4300->rdram->dram, sizeof snap_ram);
                memcpy(snap_r, r4300_regs(r4300), sizeof snap_r);
                live_regs(r4300, snap_f);
                snap_hi = *r4300_mult_hi(r4300); snap_lo = *r4300_mult_lo(r4300);
                trk = g; trk_ra = ra; trk_sp = (uint32_t)r4300_regs(r4300)[29]; trk_frame = cap_frame_no; trk_hit = g->hits;
                trk_new = 0; cap_tracking = 1;
            }
        }
        return;
    }
}

__attribute__((visibility("default"))) void cap_finish(void)
{
    if (!cap_man) return;
    for (int i = 0; i < NT; i++)
        fprintf(cap_man, "#hits\t%s\t%08X\t%llu\t%d\t%d\t%d\n", T[i].name, T[i].addr, (unsigned long long)T[i].hits, T[i].caps, T[i].nra, T[i].guided);
    fclose(cap_man); cap_man = NULL;
}
