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
#ifdef PP_CALLREC
static int pp_cr_enter(const PPPortInfo *p, const PPArg *args, int nargs);
static void pp_cr_leave(int pushed, const PPRet *r);
static int pp_cr_enter_stub(u32 addr, int nargs, const PPArg *args);
static void pp_cr_reset(void);
#endif
/* the native state's cells of the emulated stack (game/native/native_ser.c nat_cell): a converted function that was handed a pointer into a caller's
 * frame wrote a cell; they reach the live scratch when the call returns. Weak: a program without the native state has none. */
__attribute__((weak)) u64 nat_cells_mark(void);
__attribute__((weak)) void nat_cells_flush(u64 mark);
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
#ifdef PP_CALLREC
    int cr_pushed = pp_cr_enter(p, args, pp_cur_nargs);
#endif
    u64 cell_mark = (gc_mem_ops && nat_cells_mark) ? nat_cells_mark() : 0;
    if (!p->fn) pp_fault(p->name ? p->name : "port without a function", p->addr);
    PPRet r = p->fn(args);
    if (gc_mem_ops && nat_cells_flush) nat_cells_flush(cell_mark);
#ifdef PP_CALLREC
    pp_cr_leave(cr_pushed, &r);
#endif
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
void pp_port_reset(void) {
#ifdef PP_CALLREC
    pp_cr_reset();
#endif
    pp_cur_port = NULL; pp_cur_entry_sp = 0; pp_frame_top = 0; pp_frame_rom_sp = 0; pp_cur_nargs = 0; pp_call_nargs = -1; }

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
#ifdef PP_CALLREC
    {
        int cr_pushed = pp_cr_enter_stub(addr, n, a);
        PPRet r = pp_unported_call(addr, sig, label, n, a);
        pp_cr_leave(cr_pushed, &r);
        return r;
    }
#else
    return pp_unported_call(addr, sig, label, n, a);
#endif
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

#ifdef PP_CALLREC
/* ---- per-call recorder (tools/native/record_calls.py; docs: tools/native/README.md) --------------------------------
 * Records, for selected calls of ported functions, everything the native differential harness needs to replay the call
 * in isolation: the arguments, every RDRAM / shadow-stack word the call touched (read or written) with its value at
 * entry and at exit, the return value, and the calls it made to other functions (direct children: address, arguments,
 * return value, the words each changed and the words it read without changing them). Enabled by PP_CALLREC_DIR=<dir> (one file <dir>/<ROM addr>.dcc per
 * function, appended); without it nothing is recorded.
 *   PP_CALLREC_MAX=N   calls recorded per function per process (default 16): the first three, then at powers of two
 *   PP_CALLREC_FN=a,b  only these ROM addresses (hex), default every function
 *   PP_CALLREC_WORDS=N a call that touches more than N words is dropped (default 65536)
 * Touches are collected in pp_p (pp_rt.h), so every accessor, pp_copy, pp_zero and direct pp_p user is seen; accesses that
 * bypass pp_p (gc_r32 and the other core accessors, host DMA) are not. A call is dropped (counted as tainted) when a
 * different host thread touches memory while it runs, so a call that blocks in the game's thread scheduler is not
 * recorded. Words of the call's own shadow-stack frame (below its entry sp) are recorded too, so that the unconverted
 * port can be replayed exactly (it may read a local before writing it); the harness does not compare them: a native
 * function has no emulated frame.
 * Record layout (host little-endian, u32 unless noted):
 *   'DCC1' addr seq entry_sp nargs ret_kind(char) | origin(g/o/h: which implementation ran) << 8 | srclen + srclen bytes padded to 4 (the file that
 *   registered a hand port, else empty) | nargs x { kind(u32) bits(u64) } | ret.i ret.i2 ret.f(bits) ret.d(u64)
 *   | nwords | nwords x { phys_addr entry exit } | nchild | nchild x { addr nargs args.. ret(i i2 f d) nchanged nchanged x { phys_addr exit } nin nin x { phys_addr value } } */
#include <pthread.h>
#ifndef PP_CALLREC_NOSRC     /* set by the diffcheck reference build, which links no hand adapters */
int pp_hand_source(const PPPortInfo *info, const char **src, const void **pc) __attribute__((weak));   /* hand_adapters.c, when linked */
#else
#define pp_hand_source ((int (*)(const PPPortInfo *, const char **, const void **))0)
#endif
#define CR_MAXF 48
#define CR_NW (PP_MEM_SIZE >> 2)
typedef struct { u32 w, ent; } CRTouch;
typedef struct { u32 addr, nargs; PPArg args[PP_MAXARGS]; PPRet ret; u32 nchanged; u32 *chg; u32 nin; u32 *in; } CRChild;
typedef struct {
    u32 addr, entry_sp; int nargs, depth, target, child, tainted; char retk; const PPPortInfo *p;
    PPArg args[PP_MAXARGS]; pthread_t th;
    u8 *bm; CRTouch *t; u32 nt, cap;
    CRChild *kid; u32 nk, kcap;
} CRFrame;
int pp_cr_active;
static CRFrame cr_f[CR_MAXF]; static int cr_nf, cr_depth;
static int cr_init, cr_on; static const char *cr_dir; static u32 cr_max = 16, cr_maxw = 65536;
static u32 *cr_only; static int cr_nonly;
typedef struct { u32 addr, n, rec; } CRCount;
static CRCount *cr_cnt; static u32 cr_ccap = 1u << 13, cr_cused;
static long cr_tainted, cr_dropped, cr_written;
static void cr_summary(void)
{
    if (cr_on) fprintf(stderr, "PP_CALLREC: %ld records written, %ld tainted (other thread), %ld dropped (too many words)\n", cr_written, cr_tainted, cr_dropped);
}
static void cr_setup(void)
{
    cr_init = 1;
    cr_dir = getenv("PP_CALLREC_DIR");
    if (!cr_dir || !cr_dir[0]) return;
    const char *e;
    if ((e = getenv("PP_CALLREC_MAX"))) cr_max = (u32)strtoul(e, NULL, 10);
    if ((e = getenv("PP_CALLREC_WORDS"))) cr_maxw = (u32)strtoul(e, NULL, 10);
    if ((e = getenv("PP_CALLREC_FN")) && e[0]) {
        char *c = strdup(e); char *sv = NULL;
        for (char *t = strtok_r(c, ",", &sv); t; t = strtok_r(NULL, ",", &sv)) {
            cr_only = realloc(cr_only, (size_t)(cr_nonly + 1) * 4); cr_only[cr_nonly++] = (u32)strtoul(t, NULL, 16);
        }
        free(c);
    }
    cr_cnt = calloc(cr_ccap, sizeof *cr_cnt);
    cr_on = 1;
    atexit(cr_summary);
}
static int cr_select(u32 addr)
{
    if (cr_nonly) { int ok = 0; for (int i = 0; i < cr_nonly; i++) if (cr_only[i] == addr) ok = 1; if (!ok) return 0; }
    u32 i = (addr * 2654435761u) & (cr_ccap - 1);
    while (cr_cnt[i].n && cr_cnt[i].addr != addr) i = (i + 1) & (cr_ccap - 1);
    CRCount *c = &cr_cnt[i];
    if (!c->n) { c->addr = addr; if (++cr_cused * 2 > cr_ccap) { fprintf(stderr, "PP_CALLREC: count table full\n"); cr_on = 0; return 0; } }
    u32 k = c->n++;
    if (c->rec >= cr_max) return 0;
    if (k < 3 || (k & (k - 1)) == 0) { c->rec++; return 1; }
    return 0;
}
static u32 cr_word(u32 w)
{
    const u8 *b = (w << 2) < GC_RDRAM_SIZE ? gc_rdram + (w << 2) : pp_scratch + ((w << 2) - GC_RDRAM_SIZE);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}
void pp_cr_touch(u32 a, u32 n)
{
    if (!n || a < 0x80000000u || a >= 0xC0000000u) return;
    u32 p = a & 0x1FFFFFFFu;
    if (p + n > PP_MEM_SIZE || p + n < p) return;
    u32 w0 = p >> 2, w1 = (p + n - 1) >> 2;
    pthread_t me = pthread_self();
    for (int k = 0; k < cr_nf; k++) {
        CRFrame *f = &cr_f[k];
        if (f->tainted) continue;
        if (!pthread_equal(f->th, me)) { f->tainted = 1; continue; }
        if (w1 - w0 >= cr_maxw) { f->tainted = 2; continue; }
        for (u32 w = w0; w <= w1; w++) {
            if (f->bm[w >> 3] & (1u << (w & 7))) continue;
            f->bm[w >> 3] |= (u8)(1u << (w & 7));
            if (f->nt == f->cap) { f->cap = f->cap ? f->cap * 2 : 1024; f->t = realloc(f->t, (size_t)f->cap * sizeof *f->t); }
            f->t[f->nt].w = w; f->t[f->nt++].ent = cr_word(w);
            if (f->nt > cr_maxw) { f->tainted = 2; break; }
        }
    }
}
static int cr_enter(u32 addr, const PPPortInfo *p, const PPArg *args, int nargs)
{
    if (!cr_init) cr_setup();
    if (!cr_on) return 0;
    /* a child frame is a call made directly by a target frame: cr_depth == target.depth + 1 */
    int parent_target = cr_nf > 0 && cr_f[cr_nf - 1].target && cr_depth == cr_f[cr_nf - 1].depth + 1;
    int sel = p ? cr_select(addr) : 0;
    if (cr_nf >= CR_MAXF) {      /* no frame left: a target above that needed this call in its log is not recorded */
        if (parent_target) { cr_f[cr_nf - 1].tainted = 2; }
        cr_depth++; return 0;
    }
    if (!sel && !parent_target) { cr_depth++; return 0; }
    CRFrame *f = &cr_f[cr_nf];
    if (!f->bm) f->bm = calloc(CR_NW / 8 + 1, 1);
    f->addr = addr; f->p = p; f->nargs = nargs; f->target = sel; f->child = parent_target; f->tainted = 0; f->depth = cr_depth;
    f->retk = p ? p->ret : 'i'; f->entry_sp = pp_sp; f->th = pthread_self(); f->nt = 0; f->nk = 0;
    memcpy(f->args, args, sizeof(PPArg) * (size_t)(nargs < PP_MAXARGS ? nargs : PP_MAXARGS));
    cr_nf++; pp_cr_active = 1;
    cr_depth++;
    return 1;
}
static int pp_cr_enter(const PPPortInfo *p, const PPArg *args, int nargs) { return cr_enter(p->addr, p, args, nargs); }
static int pp_cr_enter_stub(u32 addr, int nargs, const PPArg *args) { return cr_enter(addr, NULL, args, nargs); }
static void pp_cr_reset(void)
{
    for (int i = 0; i < cr_nf; i++) { CRFrame *f = &cr_f[i]; for (u32 j = 0; j < f->nt; j++) f->bm[f->t[j].w >> 3] = 0; f->nt = 0; }
    cr_nf = 0; cr_depth = 0; pp_cr_active = 0;
}
static int cr_keep(const CRFrame *f, u32 w)
{   /* the port's own shadow-stack frame (below the entry sp) is an implementation detail of the port */
    u32 ph = w << 2;
    if (ph < GC_RDRAM_SIZE) return 1;
    return (0x80000000u | ph) >= f->entry_sp;
}
static void cr_args_out(FILE *o, const PPArg *a, int n)
{
    for (int i = 0; i < n; i++) {
        u32 k = (u32)(unsigned char)a[i].k; u64 bits = 0;
        switch (a[i].k) {
        case 'f': { u32 t; memcpy(&t, &a[i].v.f, 4); bits = t; } break;
        case 'd': memcpy(&bits, &a[i].v.d, 8); break;
        case 'l': bits = a[i].v.l; break;
        default: bits = a[i].v.i;
        }
        fwrite(&k, 4, 1, o); fwrite(&bits, 8, 1, o);
    }
}
static void cr_ret_out(FILE *o, const PPRet *r)
{
    u32 fb; memcpy(&fb, &r->f, 4); u64 db; memcpy(&db, &r->d, 8);
    fwrite(&r->i, 4, 1, o); fwrite(&r->i2, 4, 1, o); fwrite(&fb, 4, 1, o); fwrite(&db, 8, 1, o);
}
static void pp_cr_leave(int pushed, const PPRet *r)
{
    if (!cr_on) return;
    cr_depth--;
    if (!pushed) return;
    CRFrame *f = &cr_f[--cr_nf];
    if (!cr_nf) pp_cr_active = 0;
    if (f->tainted) { if (f->target) { if (f->tainted == 1) cr_tainted++; else cr_dropped++; } }
    else if (f->child) {
        /* a direct child of a target frame: log it there */
        CRFrame *par = &cr_f[cr_nf - 1];
        if (par->nk == par->kcap) { par->kcap = par->kcap ? par->kcap * 2 : 16; par->kid = realloc(par->kid, (size_t)par->kcap * sizeof *par->kid); }
        CRChild *c = &par->kid[par->nk++];
        c->addr = f->addr; c->nargs = (u32)f->nargs; memcpy(c->args, f->args, sizeof(PPArg) * (size_t)(f->nargs < PP_MAXARGS ? f->nargs : PP_MAXARGS));
        c->ret = *r; c->nchanged = 0; c->nin = 0; c->chg = malloc((size_t)f->nt * 8 + 8); c->in = malloc((size_t)f->nt * 8 + 8);
        for (u32 j = 0; j < f->nt; j++) {
            u32 w = f->t[j].w, now = cr_word(w);
            if (!cr_keep(f, w)) continue;
            if (now != f->t[j].ent) { c->chg[2 * c->nchanged] = w << 2; c->chg[2 * c->nchanged + 1] = now; c->nchanged++; }
            else { c->in[2 * c->nin] = w << 2; c->in[2 * c->nin + 1] = now; c->nin++; }   /* read, never changed: an input of the callee */
        }
    }
    if (f->target && !f->tainted) {
        static u32 seq; char path[1024];
        snprintf(path, sizeof path, "%s/%08X.dcc", cr_dir, f->addr);
        FILE *o = fopen(path, "ab");
        if (o) {
            u32 hdr[5] = { 0x31434344u, f->addr, seq++, f->entry_sp, (u32)f->nargs }, rk = (u32)(unsigned char)f->retk | (u32)(unsigned char)(f->p ? f->p->origin : 's') << 8, nw = 0;
            nw = f->nt;
            const char *hs = NULL; const void *hpc = NULL;
            if (f->p && pp_hand_source) pp_hand_source(f->p, &hs, &hpc);       /* the file whose adapter table registered a hand port */
            char sb[256]; u32 sl = 0;
            if (hs) { sl = (u32)snprintf(sb, sizeof sb, "%s", hs); if (sl > sizeof sb - 1) sl = sizeof sb - 1; }
            fwrite(hdr, 4, 5, o); fwrite(&rk, 4, 1, o); fwrite(&sl, 4, 1, o); fwrite(sb, 1, (sl + 3) & ~3u, o);
            cr_args_out(o, f->args, f->nargs); cr_ret_out(o, r);
            fwrite(&nw, 4, 1, o);
            for (u32 j = 0; j < f->nt; j++) {
                u32 w = f->t[j].w, v[3] = { w << 2, f->t[j].ent, cr_word(w) }; fwrite(v, 4, 3, o);
            }
            fwrite(&f->nk, 4, 1, o);
            for (u32 k = 0; k < f->nk; k++) {
                CRChild *c = &f->kid[k];
                fwrite(&c->addr, 4, 1, o); fwrite(&c->nargs, 4, 1, o); cr_args_out(o, c->args, (int)c->nargs); cr_ret_out(o, &c->ret);
                fwrite(&c->nchanged, 4, 1, o); fwrite(c->chg, 8, c->nchanged, o);
                fwrite(&c->nin, 4, 1, o); fwrite(c->in, 8, c->nin, o);
            }
            fclose(o); cr_written++;
        }
    }
    for (u32 k = 0; k < f->nk; k++) { free(f->kid[k].chg); free(f->kid[k].in); }
    f->nk = 0;
    for (u32 j = 0; j < f->nt; j++) f->bm[f->t[j].w >> 3] = 0;
    f->nt = 0;
}

/* diffcheck, thread mains (`dc-park:` in the header of the converted file): the function under test has asked for a message the replayed call log
 * has no answer for and would block on it for good. The harness leaves it by longjmp; this closes its record as a return with no value (the frames of
 * the calls still open above it are dropped), so the reference run writes the case like any other. */
void pp_cr_park_finish(void)
{
    while (cr_nf > 1) {
        CRFrame *f = &cr_f[--cr_nf];
        for (u32 j = 0; j < f->nt; j++) f->bm[f->t[j].w >> 3] = 0;
        f->nt = 0; f->nk = 0;
    }
    if (cr_nf == 1) {
        PPRet z;
        memset(&z, 0, sizeof z);
        cr_depth = 1;
        pp_cr_leave(1, &z);
    }
}
#endif
