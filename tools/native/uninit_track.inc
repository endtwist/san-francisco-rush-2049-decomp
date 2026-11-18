/* tools/native/uninit_track.inc -- first-touch tracker for the memory image (lane S1-audit-d).
 *
 * Included at the END of game/runtime/pp_registry.c of a SCRATCH copy of game/ by tools/native/uninit_run.py (game/ itself is
 * never changed). It rides on the PP_TRACE recorder hooks (pp_trace_rec / pp_trace_site / pp_trace_alloc) and records, per source
 * site, every load that reads a byte the program had not written since the byte's region was created:
 *   heap payload  = since heap_*alloc returned it (class H)       -> never written ever (N) or left by the previous occupant (S)
 *   stack frame   = since PP_FRAME opened the frame (class K)     -> never written ever (N) or left by an earlier frame (S)
 *   anything else = static data / BSS / state (class G)           -> never written by the program or the loader (N)
 *   freed heap    = read after heap_free before the next allocation (class F, U = use after free)
 * A byte counts as written when a traced store wrote it, a host copy (pp_copy / pp_zero) wrote it, or its value differs from the
 * tracker's shadow copy at a later load (the loader, a DMA or an inflate wrote it behind the tracker's back).
 *
 * Output ($UT_OUT): TSV  kind  file  line  text  func  port  reads  cls  count  nonzero  addr  value  alloc
 */
#include <stdio.h>
#include <stdlib.h>

#define UT_PHYS 0x840000u                       /* RDRAM 8 MB + the 256 KB shadow-stack scratch */
static u8  *ut_shadow;                          /* last value the tracker saw */
static u32 *ut_lastw;                           /* epoch of the last write (0 = never) */
static u32 *ut_birth;                           /* per 32-byte granule: epoch the region was created (heap payload) */
static u8  *ut_freed;                           /* per 32-byte granule: 1 while in a freed block */
static u32 *ut_sbirth;                          /* per 8 bytes of the scratch stack: epoch the frame was opened */
static u32  ut_epoch = 1;
static u32  ut_pw_phys, ut_pw_n;                /* the store announced by the last ut_rec, finished at the next call */

typedef struct { int valid; u32 a, w, cls, val, nz; const PPPortInfo *port; } UTPend;
static UTPend ut_pend;
enum { UC_GN, UC_HN, UC_HS, UC_KN, UC_KS, UC_FU, UC_OOB, UC_NCLS };
static const char *ut_cname[UC_NCLS] = { "G:never_written", "H:never_written", "H:stale_previous_occupant", "K:never_written", "K:stale_earlier_frame", "F:use_after_free", "O:outside_base_allocation" };

typedef struct { const char *file, *fn, *txt; u32 line; const PPPortInfo *port; u32 key; u64 reads; u64 n[UC_NCLS], nz[UC_NCLS]; u32 ea[UC_NCLS][2], ev[UC_NCLS][2], eal[UC_NCLS][2]; u8 used; } UTSite;
static UTSite *ut_tab; static u32 ut_cap, ut_n;

static u8 *ut_raw(u32 phys)
{
    if (phys < GC_RDRAM_SIZE) return gc_rdram + phys;
    if (phys < UT_PHYS && pp_scratch) return pp_scratch + (phys - GC_RDRAM_SIZE);
    return 0;
}
static void ut_init(void)
{
    if (ut_shadow) return;
    ut_shadow = calloc(UT_PHYS, 1); ut_lastw = calloc(UT_PHYS, 4); ut_birth = calloc(UT_PHYS >> 5, 4);
    ut_freed = calloc(UT_PHYS >> 5, 1); ut_sbirth = calloc(UT_PHYS >> 3, 4);
    atexit(pp_trace_dump);
}
static void ut_sync(u32 phys, u32 n)                    /* bytes changed behind the tracker's back count as written now */
{
    for (u32 i = 0; i < n; i++) {
        u32 p = phys + i; u8 *r = ut_raw(p);
        if (!r) continue;
        if (*r != ut_shadow[p]) { ut_shadow[p] = *r; ut_lastw[p] = ut_epoch; }
    }
}
static void ut_flush(void)
{
    if (!ut_pw_n) return;
    for (u32 i = 0; i < ut_pw_n; i++) { u8 *r = ut_raw(ut_pw_phys + i); if (r) ut_shadow[ut_pw_phys + i] = *r; }
    ut_pw_n = 0;
}
static u32 ut_phys(u32 a)
{
    u32 p = a & 0x1FFFFFFFu;
    return (a >= 0x80000000u && a < 0xC0000000u && p < UT_PHYS) ? p : 0xFFFFFFFFu;
}
static UTSite *ut_site_find(const char *f, u32 l, const char *t, const PPPortInfo *port, u32 key)
{
    if (!ut_tab) { ut_cap = 1u << 16; ut_tab = calloc(ut_cap, sizeof *ut_tab); }
    u64 h = ((u64)(uintptr_t)f * 0x9E3779B97F4A7C15ull) ^ ((u64)l * 0xC2B2AE3D27D4EB4Full) ^ ((u64)(uintptr_t)t * 0x165667B19E3779F9ull) ^ ((u64)(uintptr_t)port * 31) ^ ((u64)key * 0xD6E8FEB86659FD93ull);
    u32 i = (u32)(h >> 40) & (ut_cap - 1);
    for (;; i = (i + 1) & (ut_cap - 1)) {
        UTSite *s = &ut_tab[i];
        if (s->used && s->file == f && s->line == l && s->txt == t && s->port == port && s->key == key) return s;
        if (!s->used) {
            if (ut_n * 2 >= ut_cap) {
                UTSite *old = ut_tab; u32 oc = ut_cap; ut_cap *= 2; ut_tab = calloc(ut_cap, sizeof *ut_tab); ut_n = 0;
                for (u32 j = 0; j < oc; j++) if (old[j].used) {
                    UTSite *o = &old[j];
                    u64 g = ((u64)(uintptr_t)o->file * 0x9E3779B97F4A7C15ull) ^ ((u64)o->line * 0xC2B2AE3D27D4EB4Full) ^ ((u64)(uintptr_t)o->txt * 0x165667B19E3779F9ull) ^ ((u64)(uintptr_t)o->port * 31) ^ ((u64)o->key * 0xD6E8FEB86659FD93ull);
                    u32 k = (u32)(g >> 40) & (ut_cap - 1);
                    while (ut_tab[k].used) k = (k + 1) & (ut_cap - 1);
                    ut_tab[k] = *o; ut_n++;
                }
                free(old);
                return ut_site_find(f, l, t, port, key);
            }
            s->used = 1; s->file = f; s->line = l; s->txt = t; s->port = port; s->key = key; ut_n++;
            return s;
        }
    }
}

/* the site of an LD / ST / LDR / STR access (state.h, records.h set it just before the call of the site-less accessor) */
const char *ut_cs_file, *ut_cs_txt, *ut_cs_fn; unsigned ut_cs_line;
void ut_subst(const char **file, unsigned *line, const char **txt, const char **fn)
{
    if ((*file)[0] == '-' && !(*file)[1] && ut_cs_file) {
        *file = ut_cs_file; *line = ut_cs_line; *txt = ut_cs_txt; *fn = ut_cs_fn;
    }
    ut_cs_file = 0;
}

/* host code that reaches the mirror through pp_p (the libultra shims writing a received message through a pointer, the pak and
 * controller models, DMA/inflate buffers) writes behind the tracker's back; when it writes the same value again the shadow
 * comparison cannot see it. Every pp_p call that is not the accessor of a traced access therefore counts as a write of its range
 * (host reads count too: a copy through a host shim is not a use of the bytes). */
static int ut_acc;
void ut_skip(int k) { ut_acc = k; }
void ut_hostp(u32 a, u32 n)
{
    if (ut_acc > 0) { ut_acc--; return; }
    if (!ut_shadow) return;
    u32 p = ut_phys(a);
    if (p == 0xFFFFFFFFu || n == 0) return;
    if (p < 0x17A640u) return;          /* static region (below the heap): the loader's data sections include the zeroed BSS; a never-written verdict there means "zero state nobody set" */
    if (p + n > UT_PHYS) n = UT_PHYS - p;
    for (u32 i = 0; i < n; i++) ut_lastw[p + i] = ut_epoch;
    for (u32 i = 0; i < n; i++) { u8 *r = ut_raw(p + i); if (r) ut_shadow[p + i] = *r; }   /* shadow follows memory: no later mismatch for these bytes */
}

/* called first by PP_TRS (pp_trace_rec) for every traced access, before the access happens */
void ut_rec(u32 a, unsigned wk)
{
    ut_init(); ut_flush();
    unsigned w = wk & 0xFF, rw = (wk >> 16) & 0xFF;
    ut_acc = w == 8 ? 2 : 1;
    u32 p0 = ut_phys(a);
    ut_pend.valid = 0;
    if (p0 == 0xFFFFFFFFu || p0 + w > UT_PHYS) return;
    if (rw == 'W') {
        for (u32 i = 0; i < w; i++) { ut_lastw[p0 + i] = ut_epoch; ut_freed[(p0 + i) >> 5] = 0; }
        ut_pw_phys = p0; ut_pw_n = w;
        return;
    }
    ut_sync(p0, w);
    int cls = -1, worstN = 0, nbad = 0;
    for (u32 i = 0; i < w; i++) {
        u32 p = p0 + i, lw = ut_lastw[p];
        int c = -1;
        if (p >= GC_RDRAM_SIZE) { u32 b = ut_sbirth[(p - GC_RDRAM_SIZE) >> 3]; if (b && lw < b) c = lw ? UC_KS : UC_KN; }
        else {
            u32 b = ut_birth[p >> 5];
            if (ut_freed[p >> 5]) c = UC_FU;
            else if (b && lw < b) c = lw ? UC_HS : UC_HN;
            else if (!b && !lw) c = UC_GN;
        }
        if (c >= 0) { nbad++; if (cls < 0 || c == UC_FU) cls = c; if (!lw) worstN = 1; }
    }
    if (cls < 0) return;
    /* a zero byte the loader wrote cannot be told from a byte nobody wrote: a never-written verdict needs every byte of the access to be unwritten */
    if ((cls == UC_GN || cls == UC_HN || cls == UC_KN) && (u32)nbad < w) return;
    u32 val = 0, nz = 0;
    for (u32 i = 0; i < w && i < 4; i++) { u8 *r = ut_raw(p0 + i); u32 v = r ? *r : 0; val = val << 8 | v; if (v) nz = 1; }
    ut_pend = (UTPend){ 1, a, w, (u32)cls, val, nz, pp_cur_port };
}
/* an access `base + k` whose base lies in a heap block but whose bytes do not: out of the record the base points to */
static unsigned long long ut_oob_parsed, ut_oob_inheap, ut_oob_out;
static void ut_oob(UTSite *s, u32 a, unsigned wk, const char *txt)
{
    if (!txt || !al_map) return;
    const char *q = txt; while (*q == '(' || *q == ' ') q++;
    if (!((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '_')) return;
    while ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '_' || (*q >= '0' && *q <= '9')) q++;
    while (*q == ' ') q++;
    long k = 0;
    if (*q == '+' || *q == '-') {
        int neg = *q == '-'; q++; while (*q == ' ') q++;
        char *e; unsigned long v = strtoul(q, &e, 0); if (e == q) return;
        q = e; while (*q == 'u' || *q == 'U') q++;
        while (*q == ' ' || *q == ')') q++;
        if (*q) return;
        k = neg ? -(long)v : (long)v;
    } else { while (*q == ' ' || *q == ')') q++; if (*q) return; }
    u32 base = a - (u32)k, w = wk & 0xFF;
    ut_oob_parsed++;
    u32 id = pp_trace_blk(base);
    if (!id) return;
    ut_oob_inheap++;
    PPAlloc *A = &al_tab[id - 1];
    if (a >= A->base && a + w <= A->base + A->size) return;
    ut_oob_out++;
    s->n[UC_OOB]++;
    if (s->n[UC_OOB] <= 2) { u32 j = (u32)s->n[UC_OOB] - 1; s->ea[UC_OOB][j] = a; s->ev[UC_OOB][j] = (u32)k; s->eal[UC_OOB][j] = id; }
}
void ut_site(u32 a, unsigned wk, const char *file, unsigned line, const char *txt, const char *fn)
{
    if (((wk >> 16) & 0xFF) != 'R') return;
    int plain = file && file[0] == '-' && !file[1];
    /* every read is counted (denominator) but only the first pend matters */
    UTSite *s = ut_site_find(plain ? "-" : file, plain ? 0 : line, plain ? "-" : txt, pp_cur_port, plain ? (a >> 4) : 0);
    s->fn = fn; s->reads++;
    ut_oob(s, a, wk, txt);
    if (!ut_pend.valid || ut_pend.a != a) return;
    u32 c = ut_pend.cls;
    s->n[c]++; if (ut_pend.nz) s->nz[c]++;
    if (s->n[c] <= 2) {
        u32 k = (u32)(s->n[c] - 1);
        s->ea[c][k] = a; s->ev[c][k] = ut_pend.val;
        u32 ph = a & 0x1FFFFFFFu;
        s->eal[c][k] = (al_map && ph < GC_RDRAM_SIZE) ? al_map[ph >> 5] : 0;
    }
    ut_pend.valid = 0;
}
void ut_alloc(u32 payload)
{
    ut_init(); ut_flush();
    u32 phys = payload & 0x1FFFFFFFu;
    if (phys + 32 >= GC_RDRAM_SIZE) return;
    u8 *hb = gc_rdram + phys - 32 + 12;
    u32 size = (u32)hb[0] << 24 | (u32)hb[1] << 16 | (u32)hb[2] << 8 | hb[3];
    if (phys + size > GC_RDRAM_SIZE) size = GC_RDRAM_SIZE - phys;
    ut_sync(phys, size);
    u32 b = ++ut_epoch;
    for (u32 o = 0; o < size; o += 32) { ut_birth[(phys + o) >> 5] = b; ut_freed[(phys + o) >> 5] = 0; }
    for (u32 o = size & ~31u; o < size; o++) { (void)o; }
}
void ut_free(u32 payload, u32 size)
{
    ut_init(); ut_flush();
    u32 phys = payload & 0x1FFFFFFFu;
    if (phys + size > GC_RDRAM_SIZE) return;
    ut_sync(phys, size);
    for (u32 o = 0; o < size; o += 32) ut_freed[(phys + o) >> 5] = 1;
}
void ut_host_write(u32 a, u32 n)
{
    ut_init(); ut_flush();
    u32 p = ut_phys(a);
    if (p == 0xFFFFFFFFu) return;
    if (p + n > UT_PHYS) n = UT_PHYS - p;
    for (u32 i = 0; i < n; i++) { ut_lastw[p + i] = ut_epoch; ut_freed[(p + i) >> 5] = 0; }
    ut_pw_phys = p; ut_pw_n = n;       /* shadow is brought up to date at the next call */
}
u32 ut_frame_(u32 fp, u32 size)
{
    ut_init(); ut_flush();
    u32 p = ut_phys(fp);
    if (p == 0xFFFFFFFFu || p < GC_RDRAM_SIZE) return fp;
    if (p + size > UT_PHYS) size = UT_PHYS - p;
    ut_sync(p, size);
    u32 b = ++ut_epoch;
    for (u32 o = 0; o < size + 7; o += 8) if (((p - GC_RDRAM_SIZE + o) >> 3) < (UT_PHYS >> 3)) ut_sbirth[(p - GC_RDRAM_SIZE + o) >> 3] = b;
    return fp;
}

void ut_dump(void)
{
    const char *p = getenv("UT_OUT");
    if (!p || !ut_tab) return;
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "kind\tfile\tline\ttext\tfunc\tport\treads\tcls\tcount\tnonzero\taddr\tvalue\talloc\n");
    fprintf(f, "C\t-\t0\toob_check\t-\t0x00000000\t%llu\tparsed_base_plus_const\t%llu\t%llu\t-\t-\t-\n", ut_oob_parsed, ut_oob_inheap, ut_oob_out);
    for (u32 i = 0; i < ut_cap; i++) if (ut_tab[i].used) {
        UTSite *s = &ut_tab[i];
        int any = 0;
        for (int c = 0; c < UC_NCLS; c++) if (s->n[c]) any = 1;
        if (!any) continue;
        for (int c = 0; c < UC_NCLS; c++) if (s->n[c]) {
            u32 ph = s->ea[c][0] & 0x1FFFFFFFu, id = s->eal[c][0];
            char al[96] = "-";
            if (id && id <= al_n) snprintf(al, sizeof al, "0x%08X/0x%08X/%u+%u", al_tab[id - 1].p1, al_tab[id - 1].p2, al_tab[id - 1].size, s->ea[c][0] - al_tab[id - 1].base);
            (void)ph;
            fprintf(f, "U\t%s\t%u\t%s\t%s\t0x%08X\t%llu\t%s\t%llu\t%llu\t0x%08X\t0x%08X\t%s\n", s->file, s->line, s->txt, s->fn ? s->fn : "-",
                    s->port ? s->port->addr : 0, (unsigned long long)s->reads, ut_cname[c], (unsigned long long)s->n[c], (unsigned long long)s->nz[c],
                    s->ea[c][0], s->ev[c][0], al);
        }
    }
    fclose(f);
}
