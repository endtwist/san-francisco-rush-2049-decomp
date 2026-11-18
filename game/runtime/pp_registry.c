/*
 * pp_registry — pp_call dispatch for the ported functions.
 *
 * Shared by the validation and production builds; they differ only in which pp_unported_call is
 * linked (pp_fallback_rom.c runs the ROM in mipsi, pp_fallback_stub.c is a loud stub). The
 * production table is registry_prod.c, and pp_rt_init() or the first pp_call installs the hand
 * adapters (pp_registry_init_hook -> pp_hand_install). Dispatch order for pp_call(addr, ...)
 * when pp_prefer_ports: the hand-port adapter (if installed and pp_use_hand); then the
 * override or generated port from the registry table (one of the two per address); then
 * pp_unported_call. Every thunk receives PP_MAXARGS PPArgs, zero-filled past the caller's
 * count, and the caller's count in pp_cur_nargs. Ports in the overlay range
 * (0x8038A400..0x803BB380) dispatch through pp_ovl_dispatch: they are the function at their
 * address only while their code image is resident (game flags 0x8011ED00 / 0x8011ED04).
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "state.h"
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

u8 *pp_scratch;
u32 pp_sp;
int pp_prefer_ports = 1;
int pp_use_hand = 1;
const PPPortInfo *const *pp_hand_table;
long pp_port_calls, pp_unported_calls;
jmp_buf *pp_fault_jmp;              /* armed by test drivers */
char pp_fault_msg[200];

/* weak default: validation builds install hand adapters themselves (or not);
 * the production registry_prod.c overrides it with pp_hand_install() */
__attribute__((weak)) void pp_registry_init_hook(void) {}
static int g_hook_done;
static void run_init_hook(void)
{
    if (g_hook_done) return;
    g_hook_done = 1;
    pp_registry_init_hook();
}

void pp_rt_init(void)
{
    run_init_hook();
    gc_rdram_init();
    if (!pp_scratch) {
        pp_scratch = (u8 *)calloc(1, PP_SCRATCH_SIZE);
        if (!pp_scratch) gc_fatal("pp_rt_init: cannot allocate shadow stack");
    }
    if (!pp_sp) pp_sp = PP_STACK_TOP;
}

void pp_fault(const char *what, u32 addr)
{
    snprintf(pp_fault_msg, sizeof pp_fault_msg, "%s (0x%08X)", what, addr);
    if (pp_fault_jmp) longjmp(*pp_fault_jmp, 1);
    gc_fatal("pp_fault: %s", pp_fault_msg);
}

u8 *pp_p_slow(u32 a, u32 n)
{
    u32 p = a & 0x1FFFFFFFu;
    if (a < 0x80000000u || a >= 0xC0000000u) pp_fault("bad address", a);
    if (!gc_rdram) pp_rt_init();
    if (p + n <= GC_RDRAM_SIZE) return gc_rdram + p;
    if (p >= GC_RDRAM_SIZE && p + n <= PP_MEM_SIZE) {
        if (!pp_scratch) pp_rt_init();
        return pp_scratch + (p - GC_RDRAM_SIZE);
    }
    pp_fault("bad address", a);
    return 0;
}

/* ---- lookup -------------------------------------------------------------- */
const PPPortInfo *pp_lookup_generated(u32 addr)
{
    int lo = 0, hi = pp_registry_count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        u32 x = pp_registry[m]->addr;
        if (x == addr) return pp_registry[m];
        if (x < addr) lo = m + 1; else hi = m - 1;
    }
    return NULL;
}

const PPPortInfo *pp_lookup_hand(u32 addr)
{
    if (!pp_hand_table) return NULL;
    for (int i = 0; pp_hand_table[i]; i++)
        if (pp_hand_table[i]->addr == addr) return pp_hand_table[i];
    return NULL;
}

const PPPortInfo *pp_lookup(u32 addr)
{
    const PPPortInfo *h = pp_use_hand ? pp_lookup_hand(addr) : NULL;
    return h ? h : pp_lookup_generated(addr);
}

const PPPortInfo *pp_lookup_name(const char *name)
{
    for (int i = 0; i < pp_registry_count; i++)
        if (!strcmp(pp_registry[i]->name, name)) return pp_registry[i];
    return NULL;
}

/* ---- calls --------------------------------------------------------------- */
const PPPortInfo *pp_cur_port;
u32 pp_cur_entry_sp;
u32 pp_frame_top, pp_frame_rom_sp;
int pp_cur_nargs, pp_call_nargs = -1;
void (*pp_port_reach_hook)(const PPPortInfo *p);
#ifdef PP_TRACE
static const PPPortInfo *pp_trace_stack[64]; static int pp_trace_depth;
#endif
PPRet pp_run_port(const PPPortInfo *p, const PPArg *args)
{
    if (pp_port_reach_hook) pp_port_reach_hook(p);
    const PPPortInfo *sv = pp_cur_port;
    u32 se = pp_cur_entry_sp, st = pp_frame_top, sr = pp_frame_rom_sp, ssp = pp_sp;
    int sn = pp_cur_nargs;
    pp_cur_port = p;
#ifdef PP_TRACE
    if (pp_trace_depth < 64) pp_trace_stack[pp_trace_depth] = p;
    pp_trace_depth++;
#endif
    pp_cur_entry_sp = pp_frame_top = pp_sp;
    pp_frame_rom_sp = 0;
    pp_cur_nargs = pp_call_nargs >= 0 ? pp_call_nargs : (int)strlen(p->sig ? p->sig : "");
    pp_call_nargs = -1;
    PPRet r = p->fn(args);
    pp_sp = ssp;     /* a port leaves pp_sp as it found it (no-op for balanced frames); releases the
                      * stack scratch of battle entries (bx_scratch_alloc under BX_ON_PP) */
    pp_cur_port = sv;
#ifdef PP_TRACE
    pp_trace_depth--;
#endif
    pp_cur_entry_sp = se;
    pp_frame_top = st;
    pp_frame_rom_sp = sr;
    pp_cur_nargs = sn;
    return r;
}
void pp_port_reset(void) { pp_cur_port = NULL; pp_cur_entry_sp = 0; pp_frame_top = 0; pp_frame_rom_sp = 0; pp_cur_nargs = 0; pp_call_nargs = -1; }

/* ---- overlay-aware dispatch (pp_rt.h) -------------------- */
int pp_ovl_resident(void)
{
    int a = LD(pp_ovl_flag_a) != 0, b = LD(pp_ovl_flag_b) != 0;
    return a && !b ? 1 : b && !a ? 2 : 0;   /* both set never happens (one region); treat as unknown */
}
PPRet pp_ovl_dispatch(int image, pp_thunk fn, const PPArg *args)
{
    if (pp_ovl_resident() == image) return fn(args);
    const PPPortInfo *me = pp_cur_port;
    if (!me) gc_fatal("pp_ovl_dispatch: no running port");
    /* label: what actually runs there (a static string: the stub sink keeps the pointer) */
    int res = pp_ovl_resident();
    const char *lab = res == 1 ? "overlay: image A (front end) resident, no image-A port"
                    : res == 2 ? "overlay: image B (battle) resident, no image-B port"
                               : "overlay: no image resident (flags 0x8011ED00/04 clear)";
    (void)me->name;
    return pp_unported_call(me->addr, me->sig, lab, pp_cur_nargs, args);
}

/* calls run with exactly PP_MAXARGS PPArgs, zero-filled past the caller's n */
static PPRet call_full(u32 addr, const char *sig, const char *label, int n, const PPArg *a)
{
    if (pp_prefer_ports) {
        if (!g_hook_done) run_init_hook();
        const PPPortInfo *p = pp_lookup(addr);
        if (p) { pp_port_calls++; pp_call_nargs = n; return pp_run_port(p, a); }
    }
    pp_unported_calls++;
    return pp_unported_call(addr, sig, label, n, a);
}

PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPArg a[PP_MAXARGS];
    if (n < 0 || n > PP_MAXARGS) gc_fatal("pp_call 0x%08X %s: %d arguments (max %d)", addr, label ? label : "?", n, PP_MAXARGS);
    if (n) memcpy(a, args, sizeof(PPArg) * (size_t)n);
    memset(a + n, 0, sizeof(PPArg) * (size_t)(PP_MAXARGS - n));
    for (int i = n; i < PP_MAXARGS; i++) a[i].k = 'i';
    return call_full(addr, sig, label, n, a);
}

#define COLLECT() PPArg a[PP_MAXARGS]; va_list ap; va_start(ap, n); \
    if (n < 0 || n > PP_MAXARGS) gc_fatal("pp_call_* 0x%08X %s: %d arguments (max %d)", addr, label ? label : "?", n, PP_MAXARGS); \
    for (int i = 0; i < n; i++) a[i] = va_arg(ap, PPArg); va_end(ap); \
    memset(a + n, 0, sizeof(PPArg) * (size_t)(PP_MAXARGS - n)); \
    for (int i = n; i < PP_MAXARGS; i++) a[i].k = 'i'
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); call_full(addr, sig, label, n, a); }
u32  pp_call_i(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return call_full(addr, sig, label, n, a).i; }
f32  pp_call_f(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return call_full(addr, sig, label, n, a).f; }
f64  pp_call_d(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return call_full(addr, sig, label, n, a).d; }
u64  pp_call_l(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); PPRet r = call_full(addr, sig, label, n, a);
    return (u64)r.i << 32 | r.i2; }

void (*pp_spin_hook)(void);
void pp_spin(void)
{
    if (pp_spin_hook) pp_spin_hook();
    else pp_fault("busy-wait with no other thread to end it (pp_spin_hook unset)", 0);
}


#ifdef PP_TRACE
/* memory-access recorder (pp_rt.h PP_TRACE): open-addressing table of unique
 * (port ROM address, RDRAM address, width, type, r/w) -> count; shadow-stack addresses (>= 8 MB) fold into one
 * address per port. Written as a TSV to $PP_TRACE_OUT at exit. */
#include <stdio.h>
#include <stdlib.h>
typedef struct { u32 fn, addr, wk; u64 n; } PPTraceRow;
static PPTraceRow *tr_tab; static u32 tr_cap, tr_used;
void pp_trace_dump(void);
void pp_trace_rec(u32 a, unsigned wk)
{
    if (!tr_tab) {
        tr_cap = 1u << 20; tr_tab = calloc(tr_cap, sizeof *tr_tab);
        atexit(pp_trace_dump);
    }
    u32 fn = pp_cur_port ? pp_cur_port->addr : 0;
    if ((a & 0x1FFFFFFFu) >= 0x800000u) a = 0xFFFFFFFFu;      /* shadow stacks / non-RDRAM */
    u64 h = ((u64)fn * 0x9E3779B97F4A7C15ull) ^ ((u64)a * 0xC2B2AE3D27D4EB4Full) ^ ((u64)wk * 0x165667B19E3779F9ull);
    u32 i = (u32)(h >> 40) & (tr_cap - 1);
    for (;; i = (i + 1) & (tr_cap - 1)) {
        PPTraceRow *r = &tr_tab[i];
        if (r->n && r->fn == fn && r->addr == a && r->wk == wk) { r->n++; return; }
        if (!r->n) {
            if (tr_used * 2 >= tr_cap) {            /* grow */
                PPTraceRow *old = tr_tab; u32 oc = tr_cap;
                tr_cap *= 2; tr_tab = calloc(tr_cap, sizeof *tr_tab); tr_used = 0;
                for (u32 j = 0; j < oc; j++) if (old[j].n) {
                    u64 g = ((u64)old[j].fn * 0x9E3779B97F4A7C15ull) ^ ((u64)old[j].addr * 0xC2B2AE3D27D4EB4Full) ^ ((u64)old[j].wk * 0x165667B19E3779F9ull);
                    u32 k = (u32)(g >> 40) & (tr_cap - 1);
                    while (tr_tab[k].n) k = (k + 1) & (tr_cap - 1);
                    tr_tab[k] = old[j]; tr_used++;
                }
                free(old); pp_trace_rec(a, wk); return;
            }
            r->fn = fn; r->addr = a; r->wk = wk; r->n = 1; tr_used++; return;
        }
    }
}

/* ---- v2: per-source-site table (pp_rt.h PP_TRACE) -------------------------------------------------------------
 * Row per (file, line, address expression text, width/kind/rw): count, up to PPT_NA distinct RDRAM addresses with their counts and
 * the heap allocation each address belonged to when it was first seen. Allocations: pp_trace_alloc() is called by
 * the heap allocators (game/memory/heap_*alloc*.c, PP_TRACE only) with the payload address; an allocation is
 * (allocating port = nearest port on the port stack that is not a heap_* function, the one below it, size). */
#define PPT_NA 16
typedef struct { const char *file, *fn, *txt; u32 line, wk, n, na, over; u32 addr[PPT_NA], cnt[PPT_NA], blk[PPT_NA]; } PPSite;
static PPSite *st_tab; static u32 st_cap, st_used;
typedef struct { u32 base, size, p1, p2; } PPAlloc;
static PPAlloc *al_tab; static u32 al_n, al_cap;
static u32 *al_map;                                  /* RDRAM / 32 -> alloc id + 1 */
void pp_trace_alloc(u32 payload)
{
    if (!al_map) { al_map = calloc((GC_RDRAM_SIZE >> 5) + 1, 4); atexit(pp_trace_dump); }
    u32 phys = payload & 0x1FFFFFFFu;
    if (phys + 32 >= GC_RDRAM_SIZE) return;
    u8 *hb = gc_rdram + phys - 32 + 12;
    u32 size = (u32)hb[0] << 24 | (u32)hb[1] << 16 | (u32)hb[2] << 8 | hb[3];
    if (phys + size > GC_RDRAM_SIZE) size = GC_RDRAM_SIZE - phys;
    u32 p[2] = {0, 0}; int k = 0;
    for (int d = (pp_trace_depth < 64 ? pp_trace_depth : 64) - 1; d >= 0 && k < 2; d--) {
        const PPPortInfo *q = pp_trace_stack[d];
        if (q->name && !strncmp(q->name, "heap_", 5)) continue;
        p[k++] = q->addr;
    }
    if (al_n == al_cap) { al_cap = al_cap ? al_cap * 2 : 4096; al_tab = realloc(al_tab, al_cap * sizeof *al_tab); }
    al_tab[al_n] = (PPAlloc){payload, size, p[0], p[1]};
    for (u32 o = 0; o < size; o += 32) al_map[(phys + o) >> 5] = al_n + 1;
    al_n++;
}
static u32 pp_trace_blk(u32 a)
{
    u32 ph = a & 0x1FFFFFFFu;
    if (!al_map || ph >= GC_RDRAM_SIZE) return 0;
    u32 id = al_map[ph >> 5];
    if (!id) return 0;
    PPAlloc *q = &al_tab[id - 1];
    return (a >= q->base && a < q->base + q->size) ? id : 0;
}
static u64 st_hash(const char *f, u32 l, const char *c, u32 wk)
{ return ((u64)(uintptr_t)f * 0x9E3779B97F4A7C15ull) ^ ((u64)l * 0xC2B2AE3D27D4EB4Full) ^ ((u64)(uintptr_t)c * 0x165667B19E3779F9ull) ^ ((u64)wk * 0xD6E8FEB86659FD93ull); }
static PPSite *st_find(const char *f, u32 l, const char *c, u32 wk, int mk);
static void st_grow(void)
{
    PPSite *old = st_tab; u32 oc = st_cap;
    st_cap = st_cap ? st_cap * 2 : 1u << 16; st_tab = calloc(st_cap, sizeof *st_tab); st_used = 0;
    for (u32 j = 0; j < oc; j++) if (old[j].n) {
        u32 k = (u32)(st_hash(old[j].file, old[j].line, old[j].txt, old[j].wk) >> 40) & (st_cap - 1);
        while (st_tab[k].n) k = (k + 1) & (st_cap - 1);
        st_tab[k] = old[j]; st_used++;
    }
    free(old);
}
static PPSite *st_find(const char *f, u32 l, const char *c, u32 wk, int mk)
{
    if (!st_tab) { st_grow(); atexit(pp_trace_dump); }
    u32 i = (u32)(st_hash(f, l, c, wk) >> 40) & (st_cap - 1);
    for (;; i = (i + 1) & (st_cap - 1)) {
        PPSite *r = &st_tab[i];
        if (r->n && r->file == f && r->line == l && r->txt == c && r->wk == wk) return r;
        if (!r->n) {
            if (st_used * 2 >= st_cap) { st_grow(); return st_find(f, l, c, wk, mk); }
            r->file = f; r->line = l; r->txt = c; r->wk = wk; st_used++; return r;
        }
    }
}
void pp_trace_site(u32 a, unsigned wk, const char *file, unsigned line, const char *txt, const char *fn)
{
    PPSite *r = st_find(file, line, txt, wk, 1);
    r->fn = fn; r->n++;
    if ((a & 0x1FFFFFFFu) >= 0x800000u) a = 0xFFFFFFFFu;
    for (u32 i = 0; i < r->na; i++) if (r->addr[i] == a) { r->cnt[i]++; return; }
    if (r->na == PPT_NA) { r->over++; return; }
    r->addr[r->na] = a; r->cnt[r->na] = 1; r->blk[r->na] = a == 0xFFFFFFFFu ? 0 : pp_trace_blk(a); r->na++;
}
static void pp_trace_dump_site(void)
{
    const char *p = getenv("PP_TRACE_SITE_OUT");
    if (!p || !st_tab) return;
    FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "#alloc\tid\tbase\tsize\tport1\tport2\n");
    for (u32 i = 0; i < al_n; i++) fprintf(f, "A\t%u\t0x%08X\t%u\t0x%08X\t0x%08X\n", i + 1, al_tab[i].base, al_tab[i].size, al_tab[i].p1, al_tab[i].p2);
    fprintf(f, "#site\tfile\tline\ttext\tfunc\twidth\ttype\trw\tcount\tover\taddr:count:alloc,...\n");
    for (u32 i = 0; i < st_cap; i++) if (st_tab[i].n) {
        PPSite *r = &st_tab[i];
        fprintf(f, "S\t%s\t%u\t%s\t%s\t%u\t%c\t%c\t%u\t%u\t", r->file, r->line, r->txt, r->fn, r->wk & 0xFF, (r->wk >> 8) & 0xFF, (r->wk >> 16) & 0xFF, r->n, r->over);
        for (u32 j = 0; j < r->na; j++) fprintf(f, "%s0x%08X:%u:%u", j ? "," : "", r->addr[j], r->cnt[j], r->blk[j]);
        fprintf(f, "\n");
    }
    fclose(f);
}
void pp_trace_dump(void)
{
    static int done; if (done) return; done = 1;
    pp_trace_dump_site();
    if (!tr_tab) return;
    const char *p = getenv("PP_TRACE_OUT");
    FILE *f = fopen(p ? p : "pp_trace.tsv", "w");
    if (!f) return;
    fprintf(f, "fn\taddr\twidth\ttype\trw\tcount\n");
    for (u32 i = 0; i < tr_cap; i++) if (tr_tab[i].n) {
        PPTraceRow *r = &tr_tab[i];
        fprintf(f, "0x%08X\t0x%08X\t%u\t%c\t%c\t%llu\n", r->fn, r->addr, r->wk & 0xFF, (r->wk >> 8) & 0xFF, (r->wk >> 16) & 0xFF,
                (unsigned long long)r->n);
    }
    fclose(f);
}
#endif
