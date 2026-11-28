/*
 * dc_main.c -- the per-function differential harness (tools/native/diffcheck).
 *
 * For every recorded call of one function (tools/native/record_calls.py; pp_registry.c PP_CALLREC) it
 *   1. rebuilds the memory image the call saw: every word the call touched, at its value on entry, zero elsewhere;
 *   2. converts the image to native state (dc_native_import, dc_iface.h);
 *   3. runs the function through its registry thunk with the recorded arguments. Callees: ONE mechanism, the real callees.
 *      The function's source is compiled with every direct callee it calls renamed to a trampoline (dc.py: wrap objects,
 *      dc_callee_enter / dc_callee_leave below) that logs the callee by its ROM address (the recording key, mapped from the
 *      C symbol by tools/native/callee_interfaces.tsv and the level table) and runs the real callee linked from the
 *      production library (--lib). The logged sequence is compared with the recorded call sequence (addresses and order);
 *      the callee's effect on the state is its own. A call that still goes through the registry (a callee not yet converted)
 *      lands in dc_unported_call: it is checked against the next recorded call and answered with the recorded return value,
 *      and the words that callee changed are applied to the state (replayed callees);
 *   4. converts the native state back (dc_native_export) and compares with what the original function left:
 *      the return value, every touched word at its exit value, no other word changed, and every recorded call made,
 *      in order.
 * Each case runs in a forked child with a time limit, so a crash or a loop in the function under test is a FAIL of that
 * case and the run goes on. Output: one `CASE` line per case that failed (or every case with -v), then
 *   SUMMARY addr name cases pass fail dup skipped(--skip)
 * Exit 0 when every case passed and at least one ran; 1 on a failure; 2 on usage or an unreadable case file; 3 when
 * no case could be run (nothing recorded).
 *
 *   dc_bin [-v] [-x] [-t SECONDS] [-n MAXCASES] [--skip HASH,HASH..] --fn 0xADDR  FILE.dcc ...
 *   dc_bin --perturb K --perturb-out DIR --fn 0xADDR FILE.dcc ...      (the reference build, diffcheck --perturb)
 */
#include "dc_iface.h"
#include <fenv.h>
#include <setjmp.h>
#include <stdarg.h>
#include <signal.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dirent.h>
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#if __has_include("runtime/pp_shadow.h")
#include "runtime/pp_shadow.h"   /* the shadow stacks (pp_sp a host pointer into them) */
#else
/* a tree before game/runtime/pp_shadow.h (the perturb reference): pp_sp is the N64 address itself */
static inline u32 pp_sp_n64(void) { return pp_sp; }
static inline void pp_sp_set_n64(u32 n64) { pp_sp = n64; }
#endif

/* provided by the generated dc_targets.c */
const PPPortInfo *dc_find(u32 addr);

extern jmp_buf *pp_fault_jmp;
/* Thread mains (`dc-park:` in the header of the converted file, or DC_PARK=1): the function never returns, it loops on osRecvMesg. The recorded call log
 * is the messages it handles; when the log has no more calls and the function asks for the next message (a blocking osRecvMesg) it would wait for good: the
 * case ends there (longjmp) as a return with no value, and the comparison runs as for any case. The reference run does the same and closes its record
 * (pp_cr_park_finish, PP_CALLREC builds). Any other call beyond the log is an extra call, as before. */
static int g_park;
static jmp_buf *g_park_jb;
__attribute__((weak)) void pp_cr_park_finish(void) {}      /* the recorder's (pp_registry.c) replaces it in a PP_CALLREC build */
extern char pp_fault_msg[200];

typedef struct { u32 k; u64 bits; } DArg;
typedef struct { u32 addr, nargs; DArg a[PP_MAXARGS]; u32 ri, ri2, rf; u64 rd; u32 nchg; u32 *chg; u32 nin; u32 *in; } DChild;
/* a switch event of the recording (a 'DCC2' record: game/runtime/pp_registry.c of the recorder): the words other threads wrote while the call's thread waited
 * in switch point `ordinal` (1, 2, ...) of direct child `child` (osRecvMesg / osSendMesg / ... or a busy-wait, address `sw`) */
typedef struct { u32 child, ordinal, sw, n; u32 *w; int applied; } DEvent;
typedef struct {
    u32 addr, seq, entry_sp, nargs, retk; DArg a[PP_MAXARGS]; u32 ri, ri2, rf; u64 rd;
    u32 nw; u32 *w; u32 nk; DChild *kid; const char *file; int idx; u64 hash, xhash;   /* xhash: hash with the exit words (duplicates) */
    u32 nev; DEvent *ev;
    int sess;      /* its recording session + 1 (sessions_prepare; 0: none) */
    u32 sess_seq;  /* its call sequence number in the session (a perturbed variant's record has 0: its seed's) */
} DCase;

static DCase *g_cases; static int g_ncases, g_capcases;
static void add_consts(DCase *c);
static u8 *g_prer, *g_pres;           /* image before the call */
static const PPPortInfo *g_info;

static int rd32(FILE *f, u32 *v) { return fread(v, 4, 1, f) == 1; }
static int rd64(FILE *f, u64 *v) { return fread(v, 8, 1, f) == 1; }

static u64 mix(u64 h, u64 v) { h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); return h; }

static int read_args(FILE *f, DArg *a, u32 n)
{
    if (n > PP_MAXARGS) return 0;
    for (u32 i = 0; i < n; i++) if (!rd32(f, &a[i].k) || !rd64(f, &a[i].bits)) return 0;
    return 1;
}
static int read_ret(FILE *f, u32 *i, u32 *i2, u32 *fb, u64 *d)
{
    return rd32(f, i) && rd32(f, i2) && rd32(f, fb) && rd64(f, d);
}

/* reads every record of one file whose function is `want` */
static int load_file(const char *path, u32 want)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "dc: cannot open %s\n", path); return -1; }
    int idx = 0;
    for (;;) {
        u32 hdr[5];
        if (fread(hdr, 4, 5, f) != 5) break;
        if (hdr[0] != 0x31434344u && hdr[0] != 0x32434344u) { fprintf(stderr, "dc: %s: bad record magic\n", path); fclose(f); return -1; }
        DCase c; memset(&c, 0, sizeof c);
        c.addr = hdr[1]; c.seq = hdr[2]; c.entry_sp = hdr[3]; c.nargs = hdr[4]; c.file = path; c.idx = idx++;
        u32 sl = 0;
        if (!rd32(f, &c.retk) || !rd32(f, &sl) || sl > 256 || fseek(f, (long)((sl + 3) & ~3u), SEEK_CUR) || !read_args(f, c.a, c.nargs) || !read_ret(f, &c.ri, &c.ri2, &c.rf, &c.rd) || !rd32(f, &c.nw)) goto trunc;
        c.w = malloc((size_t)c.nw * 12 + 4);
        if (fread(c.w, 12, c.nw, f) != c.nw) goto trunc;
        if (!rd32(f, &c.nk)) goto trunc;
        c.kid = calloc(c.nk ? c.nk : 1, sizeof *c.kid);
        for (u32 k = 0; k < c.nk; k++) {
            DChild *d = &c.kid[k];
            if (!rd32(f, &d->addr) || !rd32(f, &d->nargs) || !read_args(f, d->a, d->nargs) || !read_ret(f, &d->ri, &d->ri2, &d->rf, &d->rd) ||
                !rd32(f, &d->nchg)) goto trunc;
            d->chg = malloc((size_t)d->nchg * 8 + 4);
            if (fread(d->chg, 8, d->nchg, f) != d->nchg) goto trunc;
            if (!rd32(f, &d->nin)) goto trunc;
            d->in = malloc((size_t)d->nin * 8 + 4);
            if (fread(d->in, 8, d->nin, f) != d->nin) goto trunc;
        }
        if (hdr[0] == 0x32434344u) {
            if (!rd32(f, &c.nev)) goto trunc;
            c.ev = calloc(c.nev ? c.nev : 1, sizeof *c.ev);
            for (u32 e = 0; e < c.nev; e++) {
                DEvent *v = &c.ev[e];
                if (!rd32(f, &v->child) || !rd32(f, &v->ordinal) || !rd32(f, &v->sw) || !rd32(f, &v->n)) goto trunc;
                v->w = malloc((size_t)v->n * 8 + 4);
                if (fread(v->w, 8, v->n, f) != v->n) goto trunc;
            }
        }
        if (c.addr != want) continue;      /* (a file holds one function; a mixed file is read anyway) */
        add_consts(&c);
        u64 h = 1469598103934665603ull;
        for (u32 i = 0; i < c.nargs; i++) { h = mix(h, c.a[i].k); h = mix(h, c.a[i].bits); }
        for (u32 i = 0; i < c.nw; i++) { h = mix(h, c.w[3 * i]); h = mix(h, c.w[3 * i + 1]); }
        for (u32 k = 0; k < c.nk; k++) { h = mix(h, c.kid[k].addr); h = mix(h, c.kid[k].ri); for (u32 i = 0; i < c.kid[k].nargs; i++) h = mix(h, c.kid[k].a[i].bits); }
        for (u32 e = 0; e < c.nev; e++) { h = mix(h, c.ev[e].child); h = mix(h, c.ev[e].ordinal); for (u32 i = 0; i < 2 * c.ev[e].n; i++) h = mix(h, c.ev[e].w[i]); }
        c.hash = h;
        /* two recordings with the same inputs and a different result (hardware state outside the image: the controllers the PIF answered for) are two
         * cases; the printed hash (skip lists name it) stays the inputs' */
        for (u32 i = 0; i < c.nw; i++) h = mix(h, c.w[3 * i + 2]);
        c.xhash = h;
        if (g_ncases == g_capcases) { g_capcases = g_capcases ? g_capcases * 2 : 64; g_cases = realloc(g_cases, (size_t)g_capcases * sizeof *g_cases); }
        g_cases[g_ncases++] = c;
        continue;
trunc:
        fprintf(stderr, "dc: %s: truncated record %d\n", path, idx - 1);
        break;       /* a run killed mid-write leaves a partial last record: the complete ones are used */
    }
    fclose(f);
    return 0;
}

/* ---- replay state of one case (in the child) ----------------------------------------------------------------------- */
/* Frame cells a converted function staged for a replayed call (game/native/nat_stage.h: nat_stage_hook). The words the original's callee read
 * from the caller's own frame are checked only for these: a native function has no frame, so an unstaged frame word is not comparable. */
extern void (*nat_stage_hook)(u32 n64, u32 words);
__attribute__((weak)) void (*nat_stage_hook)(u32 n64, u32 words) = 0;
__attribute__((weak)) int nat_harness_replay = 0;   /* game/native/nat_host.c (a tree before it: weak) */
static unsigned char g_staged[PP_SCRATCH_SIZE / 4 + 1];
static void stage_mark(u32 n64, u32 words)
{
    u32 p = n64 & 0x1FFFFFFFu;
    if (p < GC_RDRAM_SIZE) return;
    for (u32 i = 0; i < words; i++) { u32 k = (p - GC_RDRAM_SIZE) / 4 + i; if (k < sizeof g_staged) g_staged[k] = 1; }
}
static int stage_is_marked(u32 p) { u32 k = (p - GC_RDRAM_SIZE) / 4; return p >= GC_RDRAM_SIZE && k < sizeof g_staged && g_staged[k]; }
static int g_perturb_run;      /* 1: running a perturbed variant on the reference to record it: no comparison with the recording */
static const DCase *cur;

/* The span in bytes from n64 that the recorded call touched within `limit` bytes of it (0: nothing): the generated entries (dc_thunk.h) size the host copy
 * of a pointer argument by it; a word the call never touched is zero in the image and holds nothing the function could read. */
u32 dc_case_extent(u32 n64, u32 limit)
{
    u32 base = n64 & 0x1FFFFFFFu, hi = 0;
    if (!cur) return 0;
    for (u32 i = 0; i < cur->nw; i++) {
        u32 p = cur->w[3 * i];
        if (p + 4 > base && (p >= base ? p - base < limit : 1) && p + 4 > hi) hi = p + 4;      /* the word that holds the first bytes of an unaligned pointer counts too */
    }
    return hi > base ? hi - base : 0;
}
static u32 next_kid;
static char why[16384]; static int nwhy, failed;
static void fail(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void fail(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    if (nwhy < (int)sizeof why - 2) nwhy += vsnprintf(why + nwhy, sizeof why - (size_t)nwhy, fmt, ap);
    va_end(ap);
    if (nwhy < (int)sizeof why - 2) why[nwhy++] = ';';
    failed = 1;
}

static void poke_word(u8 *r, u8 *s, u32 phys, u32 v)
{
    u8 *b = phys < GC_RDRAM_SIZE ? r + phys : s + (phys - GC_RDRAM_SIZE);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v;
}
static u32 peek_word(const u8 *r, const u8 *s, u32 phys)
{
    const u8 *b = phys < GC_RDRAM_SIZE ? r + phys : s + (phys - GC_RDRAM_SIZE);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}

/* The exit value of a word the recorded call touched (1 when the call touched it, *val = its value after the call; 0 otherwise): for entries that infer a
 * value the original never read from the words it wrote (harness/dc_font.h). */
int dc_case_exit_word(u32 n64, u32 *val)
{
    u32 phys = n64 & 0x1FFFFFFFu;

    if (!cur) return 0;
    for (u32 i = 0; i < cur->nw; i++)
        if (cur->w[3 * i] == phys) { *val = cur->w[3 * i + 2]; return 1; }
    return 0;
}

/* The highest place the recorded call names from lo on (N64 addresses; 1 with *last that place, 0: none): a word it touched in [lo, words_hi), or the value
 * a word it touched holds at entry or exit that points to a record in [lo, values_hi) (`stride` bytes a record from lo: an address the call computes
 * and stores without reading the record, or a pointer it reads and passes on: the glyph pages text.page_tex lists). The extent of a table the original reads or names past the count the case and its session
 * hold, or without reading the count at all (harness/dc_tex_banks.h). */
int dc_case_last_named_in(u32 lo, u32 words_hi, u32 values_hi, u32 stride, u32 *last)
{
    u32 plo = lo & 0x1FFFFFFFu, best = 0;
    int found = 0;

    if (!cur) return 0;
    for (u32 i = 0; i < cur->nw; i++)
        for (u32 k = 0; k < 3; k++) {
            u32 v = cur->w[3 * i + k], phi = (k == 0 ? words_hi : values_hi) & 0x1FFFFFFFu;
            if (k > 0 && ((v & 0xE0000000u) != 0x80000000u || ((v & 0x1FFFFFFFu) - plo) % stride != 0)) continue;
            v &= 0x1FFFFFFFu;
            if (v >= plo && v < phi && (!found || v > best)) { best = v; found = 1; }
        }
    if (found) *last = 0x80000000u | best;
    return found;
}

/* the importer's question (native_ser.c array_extent): the last record of `stride` bytes from n64 on, below hi, that the recorded call names: a word it
 * touched there (a node it reads by its index: snd_node_slot), or the entry or exit value of a word it touched that points to a record there (the links
 * of a pool it walks). hi ends the span before another object (native_ser.c named_span_end). */
int dc_extent_named(u32 n64, u32 hi, u32 stride, u32 *last)
{
    u32 plo = n64 & 0x1FFFFFFFu, phi = hi & 0x1FFFFFFFu, best = 0;
    int found = 0;

    if (!cur || stride == 0) return 0;
    for (u32 i = 0; i < cur->nw; i++)
        for (u32 k = 0; k < 3; k++) {
            u32 v = cur->w[3 * i + k];
            if (k > 0 && (v & 0xE0000000u) != 0x80000000u) continue;
            v &= 0x1FFFFFFFu;
            if (v < plo || v >= phi || (k > 0 && (v - plo) % stride != 0)) continue;
            v = plo + (v - plo) / stride * stride;
            if (!found || v > best) { best = v; found = 1; }
        }
    if (found) *last = 0x80000000u | best;
    return found;
}

/* the ROM address of the function the case calls (0: no case): for a dc-pre statement of a file that holds several functions */
u32 dc_case_addr(void)
{
    return cur ? cur->addr : 0;
}

/* The entry value of a word the recorded call touched or read (1 when the case holds it): for an argument the original takes from its caller's frame (dc_args.h). */
int dc_case_entry_word(u32 n64, u32 *val)
{
    u32 phys = n64 & 0x1FFFFFFFu;

    if (!cur) return 0;
    for (u32 i = 0; i < cur->nw; i++)
        if (cur->w[3 * i] == phys) { *val = cur->w[3 * i + 1]; return 1; }
    return 0;
}

/* The result of the n-th recorded call of the callee at `addr` (1 when the case recorded such a call): for dc-pre statements that make the object an answered
 * callee returns a pointer to. */
int dc_case_kid_result(u32 addr, u32 n, u32 *ret)
{
    if (!cur) return 0;
    for (u32 k = 0; k < cur->nk; k++)
        if (cur->kid[k].addr == addr && n-- == 0) { *ret = cur->kid[k].ri; return 1; }
    return 0;
}

/* Argument `arg` of the n-th recorded call of the callee at `addr` (1 when the case recorded such a call with that many arguments): for dc-pre statements
 * that give a host object of the native code the N64 address the original passed (harness/dc_sched_client.h). */
int dc_case_kid_arg(u32 addr, u32 n, u32 arg, u32 *val)
{
    if (!cur) return 0;
    for (u32 k = 0; k < cur->nk; k++)
        if (cur->kid[k].addr == addr && n-- == 0) {
            if (arg >= cur->kid[k].nargs || arg >= PP_MAXARGS) return 0;
            *val = (u32)cur->kid[k].a[arg].bits;
            return 1;
        }
    return 0;
}

/* The number of words the n-th recorded call of the callee at `addr` changed and read (1 when the case recorded such a call): for dc-pre statements that infer
 * an entry word from what a callee answered from a seed log did (harness/dc_pad.h). */
int dc_case_kid_touched(u32 addr, u32 n, u32 *nchg, u32 *nin)
{
    if (!cur) return 0;
    for (u32 k = 0; k < cur->nk; k++)
        if (cur->kid[k].addr == addr && n-- == 0) { *nchg = cur->kid[k].nchg; *nin = cur->kid[k].nin; return 1; }
    return 0;
}

/* A word of the memory the original held but did not read, which the native model needs (a count that sizes an object the model makes from the words: the
 * recorded call touched only what the original read). The word becomes part of the entry image and of the native state, so it is no stray write; dc-pre
 * statements call it (harness/dc_font.h). */
void dc_assume_word(u32 n64, u32 v)
{
    u32 phys = n64 & 0x1FFFFFFFu;

    poke_word(g_prer, g_pres, phys, v);
    dc_native_patch(&phys, &v, 1);
}

/* A word the state module's import completes from the words the case holds (a heap block's size from the gap to the next header: the native heap
 * bounds a payload by it, the original never read it): it becomes part of the entry image, so the export's copy is no stray write. The native
 * state already holds it (the import made it). */
void dc_assume_entry_word(u32 n64, u32 v)
{
    if (g_prer) poke_word(g_prer, g_pres, n64 & 0x1FFFFFFFu, v);
}

/* the state module's step between the import and the call (dc_iface.h); a module that has none leaves the state as imported */
__attribute__((weak)) void dc_native_prepare(const u32 *w, u32 nw, const char *objects) { (void)w; (void)nw; (void)objects; }
__attribute__((weak)) void dc_native_heap_arg(u32 n64) { (void)n64; }
__attribute__((weak)) void *dc_native_payload_arg(u32 n64) { (void)n64; return NULL; }
__attribute__((weak)) void *dc_native_platform_block(u32 n64) { (void)n64; return NULL; }
__attribute__((weak)) void dc_native_complete(u8 *rdram, u8 *scratch, const u32 *w, u32 nw) { (void)rdram; (void)scratch; (void)w; (void)nw; }
static const char *g_objects = "";      /* --objects NAME,ROOT.MEMBER,...: pointers whose objects the state module makes (dc_iface.h) */
__attribute__((weak)) u64 dc_native_answer_ptr(const char *type, u32 w) { (void)type; return w; }
__attribute__((weak)) void dc_native_poke_local(u32 n64, u32 val) { (void)n64; (void)val; }
__attribute__((weak)) void dc_native_export_final(u8 *rdram, u8 *scratch) { (void)rdram; (void)scratch; }
__attribute__((weak)) void *dc_native_ptr(u32 n64) { return (void *)(uintptr_t)n64; }
__attribute__((weak)) void dc_native_patch(const u32 *phys, const u32 *val, int n)
{
    if (dc_native_identity) { for (int i = 0; i < n; i++) pp_st_u32(0x80000000u | phys[i], val[i]); return; }   /* through pp_p: a PP_CALLREC build sees the callee's effect */
    dc_native_export(gc_rdram, pp_scratch);
    for (int i = 0; i < n; i++) poke_word(gc_rdram, pp_scratch, phys[i], val[i]);
    dc_native_import(gc_rdram, pp_scratch);
}

static int arg_is_stack(const DArg *a) { return a->k == 'i' && a->bits >= 0x80800000u && a->bits < 0x80840000u; }
static int args_equal(const DArg *rec, u32 i, const PPArg *got)
{
    const DArg *r = &rec[i];
    if ((char)r->k != got->k) return 0;
    switch (got->k) {
    case 'f': { u32 t; memcpy(&t, &got->v.f, 4); return t == (u32)r->bits; }
    case 'd': { u64 t; memcpy(&t, &got->v.d, 8); return t == r->bits; }
    case 'l': return got->v.l == r->bits;
    default:  return arg_is_stack(r) ? (got->v.i >= 0x80000000u) : got->v.i == (u32)r->bits;   /* a shadow-stack address has no native counterpart */
    }
}

/* --inline ADDR,...: callees the native function calls directly (a converted function in another file): their recorded calls are
 * left out of the call log (their arguments are native objects the replay has no address for; the callee's own evidence is its
 * own diffcheck). Not applied to the reference run of --perturb, which still makes the call through the registry. */
static u32 g_inl[256]; static int g_ninl;
static void parse_inline(const char *s)
{
    while (*s && g_ninl < 256) { char *e; g_inl[g_ninl++] = (u32)strtoul(s, &e, 16); s = *e == ',' ? e + 1 : e; if (e == s && *s) break; }
}
static int is_inl(u32 a) { for (int i = 0; i < g_ninl; i++) if (g_inl[i] == a) return 1; return 0; }

/* callees the native code calls directly (`dc-direct:` in the header of the converted file): they are converted functions with a
 * diffcheck of their own, linked into the program; their recorded calls are not looked for in the call log */
#define DC_NDIRECT 32
static u32 g_direct[DC_NDIRECT]; static int g_ndirect;
static void parse_direct(const char *s)
{
    while (*s && g_ndirect < DC_NDIRECT) {
        char *e; g_direct[g_ndirect++] = (u32)strtoul(s, &e, 16);
        if (*e == ',') e++; else break;
        s = e;
    }
}
static int case_calls(u32 a) { if (cur) for (u32 i = 0; i < cur->nk; i++) if (cur->kid[i].addr == a) return 1; return 0; }   /* the recorded call log of the case names the address */
static int dc_has_stub(u32 a);
static int is_direct(u32 a) { if (dc_has_stub(a)) return 0; for (int i = 0; i < g_ndirect; i++) if (g_direct[i] == a) return 1; return 0; }
/* --inline-queue Q,...: queues the native code operates on through a native lock of another file (nat_locks.c): the recorded OS queue calls on them are
 * not made through a trampoline and are left out of the call comparison, as a direct callee is (dc-inline-queue in tools/native/dc_headers.tsv) */
static u32 g_inlq[16]; static int g_ninlq;
static void parse_inline_queue(const char *s)
{
    while (s && *s && g_ninlq < 16) {
        char *e;
        g_inlq[g_ninlq++] = (u32)strtoul(s, &e, 16);
        if (*e != ',') break;
        s = e + 1;
    }
}
static int is_inline_queue_call(const DChild *d)
{
    if (!g_ninlq || d->nargs < 1) return 0;
    if (d->addr != 0x80006A00u && d->addr != 0x80007270u && d->addr != 0x800075E0u && d->addr != 0x80007440u) return 0;
    for (int i = 0; i < g_ninlq; i++) if ((u32)d->a[0].bits == g_inlq[i]) return 1;
    return 0;
}
static void skip_direct(u32 want)       /* leave the recorded direct callees that come before the next call (want: 0 = to the end) */
{
    while (next_kid < cur->nk && ((is_direct(cur->kid[next_kid].addr) && cur->kid[next_kid].addr != want) || is_inline_queue_call(&cur->kid[next_kid]))) next_kid++;
}

/* Real callees (the one callee mechanism of the harness): trampolines generated by dc.py (dc_wrap_<callee>) call dc_callee_enter(rom address)
 * before the real callee and dc_callee_leave() after it. The first enter of a depth is a call the function under test makes: it is checked
 * against the next recorded call (address and order; arguments are native objects, the callee's own diffcheck covers them). Registry calls
 * that the real callee itself makes (depth > 0) run for real when the harness has their entry, and fail the case otherwise. */
/* --answer ADDR,...: callees the function under test makes through a trampoline that are not run: a loader, a heap or a file read whose effect the state of the
 * case cannot reproduce. Their recorded call is checked like any other (address and order), the words the recorded call changed are applied to the native state and
 * the recorded result is returned (dc-answer in tools/native/dc_headers.tsv). Not applied to the reference run of --perturb. */
static u32 g_ans[64]; static char g_ans_type[64][48]; static int g_nans;      /* g_ans_type: the record type a pointer result names ("" for a number) */
static void parse_answer(const char *s)
{
    while (*s && g_nans < 64) {
        char *e; g_ans[g_nans] = (u32)strtoul(s, &e, 16); g_ans_type[g_nans][0] = 0;
        if (*e == '=') { size_t n = strcspn(e + 1, ","); if (n >= sizeof g_ans_type[0]) n = sizeof g_ans_type[0] - 1; memcpy(g_ans_type[g_nans], e + 1, n); g_ans_type[g_nans][n] = 0; e += 1 + strcspn(e + 1, ","); }
        g_nans++;
        s = *e == ',' ? e + 1 : e; if (e == s && *s) break;
    }
}
static int is_answer(u32 a) { for (int i = 0; i < g_nans; i++) if (g_ans[i] == a) return 1; return 0; }
static const char *answer_type(u32 a) { for (int i = 0; i < g_nans; i++) if (g_ans[i] == a) return g_ans_type[i]; return ""; }
static const DChild *g_answered;
/* --answer-ptr ADDR,...: answered callees (as --answer) whose result is a native pointer: the recorded result is the N64 address of the record, and the pointer the
 * caller gets is the host pointer the address map has for it (dc_native_host; dc-answer-ptr in tools/native/dc_headers.tsv) */
static u32 g_ansp[64]; static int g_nansp, g_answered_ptr;
static void parse_answer_ptr(const char *s)
{
    while (*s && g_nansp < 64) { char *e; g_ansp[g_nansp++] = (u32)strtoul(s, &e, 16); s = *e == ',' ? e + 1 : e; if (e == s && *s) break; }
}
static int is_answer_ptr(u32 a) { for (int i = 0; i < g_nansp; i++) if (g_ansp[i] == a) return 1; return 0; }
__attribute__((weak)) void *dc_native_host(u32 n64) { return (void *)(uintptr_t)n64; }
/* --answer-bytes ADDR,...: as --answer-ptr, for a callee that returns a pointer into resource data (a byte run the caller reads big-endian): the pointer is a byte view of
 * the words of the case at the recorded address (dc_native_bytes) */
static u32 g_ansb[64]; static int g_nansb;
static void parse_answer_bytes(const char *s)
{
    while (*s && g_nansb < 64) { char *e; g_ansb[g_nansb++] = (u32)strtoul(s, &e, 16); s = *e == ',' ? e + 1 : e; if (e == s && *s) break; }
}
static int is_answer_bytes(u32 a) { for (int i = 0; i < g_nansb; i++) if (g_ansb[i] == a) return 1; return 0; }
__attribute__((weak)) void *dc_native_bytes(u32 n64) { return (void *)(uintptr_t)n64; }
static int g_answered_bytes;
/* A callee's recorded words applied to the native state (the callee was not run: answered, or replayed). The members take them (dc_native_patch); the bytes no member holds (padding, a
 * halfword the model has no member for) live only in the image the state is exported over, so the words go there too. */
static void apply_patch(const u32 *ph, const u32 *va, int n)
{
    dc_native_patch(ph, va, n);
    if (!dc_native_identity)
        for (int i = 0; i < n; i++) poke_word(gc_rdram, pp_scratch, ph[i], va[i]);
}


/* ---- switch events (a 'DCC2' record) ----------------------------------------------------------------------------------------------------------------
 * The recording kept the words other threads wrote while the call's thread waited in a switch point (game/runtime/pp_registry.c of the recorder): event
 * (c, j) belongs to the j-th switch point (osRecvMesg, osSendMesg, osJamMesg, osStartThread, osSetThreadPri, osStopThread, osDestroyThread, osYieldThread,
 * a busy-wait) inside direct child c. The replay applies them at the same point on both sides: with the child's recorded words when the child is
 * answered (it does not run), else when the running code passes that switch point (dc_switch_point: the harness's own OS calls and pp_spin; the native
 * kernel's through nat_switch_hook). An event the run never reaches, or reaches in another switch function, fails the case. */
static int g_callee_depth;
static u32 reloc_place(u32 p);          /* --relocate (reference_bugs.tsv), below parse_relocate */
static u32 reloc_value(u32 p, u32 v);
static unsigned char *g_ev_done;
static int g_in_call;           /* the function under test is running (the import, the preparation and the export make platform calls too) */
/* the address of the function under test, when its call is running (not the import, the preparation or the export): the PIF read of __osSiRawStartDma under
 * test takes the PIF's answer from the call's own exit words (state_native.c dc_si_read_keep) */
u32 dc_case_running_function(void) { return cur && g_in_call ? cur->addr : 0; }
static u32 g_sw_next;           /* the recorded call after the last one a switch call of the function itself matched */
/* the events name the calls of the recording; with --inline the case the run compares has the inline calls left out: g_orig[k] is the recording's index of
 * call k, g_rec_kid the recording's calls (those left out included) (a switch call of the native code matches the next one of its function) */
static const u32 *g_orig; static const DChild *g_rec_kid; static u32 g_rec_nk, g_inl_next;
static u32 orig_of(u32 k) { return g_orig ? g_orig[k] : k; }
static int g_ev_child = -1;
static u32 g_si_child = 0xFFFFFFFFu, g_si_ord;      /* the direct child of the last PIF read and the reads inside it (dc_si_answer) */
static u32 g_ev_ord;
static u32 g_si_rec;                                /* the PIF reads made outside a trampoline so far (dc_si_recorded_read) */
/* the reference of a perturbed variant with real callees (DC_REF_REAL_CALLEES, dc-ref-real:): its callee depth is g_real_depth, not g_callee_depth, and its
 * calls do not walk the recorded log; g_ref_child is the recording's index of the direct callee now running for real (ref_real_call), so a switch point
 * inside it takes that callee's events, as the native run does at depth 1 */
static int g_ref_real, g_real_depth;
static u32 g_ref_child = 0xFFFFFFFFu, g_ref_next;
static void ev_reset(const DCase *c)
{
    free(g_ev_done);
    g_ev_done = calloc(c->nev + 1, 1);
    g_ev_child = -1; g_ev_ord = 0; g_sw_next = 0; g_inl_next = 0;
    g_si_child = 0xFFFFFFFFu; g_si_ord = 0; g_si_rec = 0;
    g_ref_child = 0xFFFFFFFFu; g_ref_next = 0;
}
/* a pseudo word of a switch event (the recorder's waiters_hw.patch): (DC_WAIT_WORD | a thread record's physical address) = the queue the thread waits on in
 * a receive (0: it does not wait). The reference keeps its waiters host-side, so the image does not say it; the native kernel parks its thread record on that
 * queue (state_native.c dc_native_wait), and a message the function sends wakes it as in the original. */
#define DC_WAIT_WORD 0x1F000000u
__attribute__((weak)) void dc_native_wait(u32 thread_n64, u32 queue_n64, u32 state_word) { (void)thread_n64; (void)queue_n64; (void)state_word; }   /* state_native.c's replaces it */
static void ev_apply(const DCase *c, u32 e)
{
    const DEvent *v = &c->ev[e];
    u32 *ph = malloc(v->n * 4 + 4), *va = malloc(v->n * 4 + 4);
    u32 np = 0;
    for (u32 i = 0; i < v->n; i++) if (v->w[2 * i] < GC_RDRAM_SIZE) { ph[np] = v->w[2 * i]; va[np] = v->w[2 * i + 1]; np++; }
    if (np) apply_patch(ph, va, (int)np);
    for (u32 i = 0; i < v->n; i++)
        if ((v->w[2 * i] & 0xFF000000u) == DC_WAIT_WORD && !dc_native_identity) {
            u32 t = v->w[2 * i] & 0x00FFFFFFu, st = 0;
            for (u32 j = 0; j < v->n; j++) if (v->w[2 * j] == t + 0x10u) st = v->w[2 * j + 1];
            dc_native_wait(0x80000000u | t, v->w[2 * i + 1], st);
        }
    /* another thread wrote these words: the stray-write check (words outside the recorded set must be as they were) takes them as they are after the event */
    for (u32 i = 0; i < np; i++) poke_word(g_prer, g_pres, ph[i], va[i]);
    free(ph); free(va);
    g_ev_done[e] = 1;
}
/* every event of direct child k, when the child is answered */
static void ev_child_answered(u32 k)
{
    if (!cur) return;
    k = orig_of(k);
    for (u32 e = 0; e < cur->nev; e++) if (cur->ev[e].child == k && !g_ev_done[e]) ev_apply(cur, e);
}
static int is_switch_addr(u32 a)
{
    return a == 0x80007270u || a == 0x80007440u || a == 0x800075E0u || a == 0x80007080u || a == 0x80008380u || a == 0x8000BD90u || a == 0x8000FBA0u
        || a == 0x80010110u || a == 0xFFFFFFF0u;
}
/* SI answer events (the recorder's zz_si_answers.patch): the block the PIF answered a read of PIF RAM with, the ordinal-th read inside direct child c (an ordinal
 * sequence of their own, apart from the switch points), as 16 words (DC_SI_WORD | byte offset). The PIF runs the joybus commands against the controllers and the
 * Controller Pak's memory, which no word of the image holds: the native PIF read of the same child takes the recorded block (state_native.c). 0: no such event
 * (a recording without them, or a read the recording does not have). */
#define DC_SI_READ 0xFFFFFFE0u
#define DC_SI_WORD 0x1E000000u
int dc_si_answer(u8 *block)
{
    if (!cur || !cur->nev || !g_in_call) return 0;
    /* inside a direct child the harness runs through a trampoline: that child's next read. A read the function makes without one (a callee of its own file, run
     * directly: dc-direct) is the next read of the recording, in the order the thread made them */
    int any = g_callee_depth < 1 || !next_kid;
    u32 c = any ? 0 : orig_of(next_kid - 1);
    if (!any && c != g_si_child) { g_si_child = c; g_si_ord = 0; }
    if (!any) g_si_ord++;
    for (u32 e = 0; e < cur->nev; e++) {
        const DEvent *v = &cur->ev[e];
        if (g_ev_done[e] || v->sw != DC_SI_READ || (!any && (v->child != c || v->ordinal != g_si_ord))) continue;
        for (u32 i = 0; i < v->n; i++) {
            u32 o = v->w[2 * i] & 0xFFFFFFu, w = v->w[2 * i + 1];
            if ((v->w[2 * i] & 0xFF000000u) != DC_SI_WORD || o > 60) continue;
            block[o] = (u8)(w >> 24); block[o + 1] = (u8)(w >> 16); block[o + 2] = (u8)(w >> 8); block[o + 3] = (u8)w;
        }
        g_ev_done[e] = 1;
        return 1;
    }
    return 0;
}
/* the running code passed switch point `sw` (0xFFFFFFF0: a busy-wait) */
void dc_switch_point(u32 sw)
{
    if (!cur || !cur->nev || !g_in_call) return;
    u32 c;
    if (g_callee_depth >= 1) c = orig_of(next_kid ? next_kid - 1 : 0);        /* inside the running direct child */
    else if (g_perturb_run && g_ref_real && g_real_depth >= 1) {             /* the reference: inside the direct child running for real */
        if (g_ref_child == 0xFFFFFFFFu) return;
        c = g_ref_child;
    }
    else if (g_orig && is_inl(sw)) {                                  /* a switch call the case leaves out (--inline): the recording's next call of it */
        c = g_inl_next;
        while (c < g_rec_nk && (g_rec_kid[c].addr != sw || !is_inl(g_rec_kid[c].addr))) c++;
        if (c >= g_rec_nk) c = orig_of(next_kid ? next_kid - 1 : 0); else g_inl_next = c + 1;
    } else {                                                          /* a call of the function under test itself: the recorded call of that switch function */
        c = g_sw_next > next_kid ? g_sw_next : next_kid;     /* each recorded call matches one switch call */
        while (c < cur->nk && cur->kid[c].addr != sw) c++;
        if (c >= cur->nk) {
            /* no such call of the function itself: a callee it runs without a trampoline (dc-direct, a function of its own file) waits here. Its calls are not in
             * the log, so the point belongs to the first direct callee from the next recorded call on that still has switch events */
            c = 0xFFFFFFFFu;
            for (u32 k = next_kid; k < cur->nk && is_direct(cur->kid[k].addr) && c == 0xFFFFFFFFu; k++)
                for (u32 e = 0; e < cur->nev; e++)
                    if (!g_ev_done[e] && cur->ev[e].child == orig_of(k) && cur->ev[e].sw != DC_SI_READ) { c = orig_of(k); break; }
            if (c == 0xFFFFFFFFu) {
                /* inside the last call made (a direct callee that waits), else the function's own wait after its calls: the recorder numbers a switch
                 * point by the calls logged before it (CRFrame.nk), so a busy-wait of the function itself after k calls (fe10_trackframe.c
                 * fe_track_snd_release: fe_track_snd_stop, then tf_gfx_wait) is call k. The one of the two that still has events is taken. */
                u32 prev = orig_of(next_kid ? next_kid - 1 : 0);
                u32 own = next_kid < cur->nk ? orig_of(next_kid) : (g_orig ? g_rec_nk : cur->nk);
                int prev_ev = 0, own_ev = 0;
                for (u32 e = 0; e < cur->nev; e++) {
                    if (g_ev_done[e] || cur->ev[e].sw == DC_SI_READ) continue;
                    if (cur->ev[e].child == prev) prev_ev = 1;
                    if (cur->ev[e].child == own) own_ev = 1;
                }
                /* with no call made yet (a function with no recorded calls: osCreateViManager's osStartThread and osSetThreadPri, host shims) `own` is
                 * the switch points the recorder names by the call count, once every recorded call is made */
                c = (!prev_ev && own_ev) ? own : prev;
            }
        }
        else {
            /* a switch function the code under test also calls through a trampoline (osSendMesg of nat_snd_cmd_send, inlined into its file) reached here
             * without one: from a helper of another file (nat_lock_give's send). A trampoline call runs at depth 1, so this one is the recorded call itself
             * when it is the next one (after the direct callees): it is made, and the next trampoline call is checked against the call after it */
            if (!g_perturb_run && !is_direct(sw)) {
                u32 k = next_kid;
                while (k < cur->nk && is_direct(cur->kid[k].addr)) k++;
                if (k == c) next_kid = c + 1;
            }
            g_sw_next = c + 1; c = orig_of(c);
        }
    }
    if (getenv("DC_SW_TRACE")) fprintf(stderr, "dc: switch point 0x%08X depth %d -> call %u\n", sw, g_callee_depth, c);
    if ((int)c != g_ev_child) { g_ev_child = (int)c; g_ev_ord = 0; }
    g_ev_ord++;
    for (u32 e = 0; e < cur->nev; e++) {
        if (g_ev_done[e] || cur->ev[e].child != c || cur->ev[e].ordinal != g_ev_ord || cur->ev[e].sw == DC_SI_READ) continue;
        if (cur->ev[e].sw != sw) { fail("switch event %u (call %u, switch point %u): made 0x%08X, recorded 0x%08X", e, c, g_ev_ord, sw, cur->ev[e].sw); g_ev_done[e] = 1; return; }
        ev_apply(cur, e);
    }
}
/* the native kernel's switch points (game/native/nat_platform.c, nat_kernel_view.h NatSwitchPoint: start, stop, destroy, yield, set priority, send, jam,
 * receive) and the ROM address of the OS function of each, the switch function a recorded event names */
__attribute__((weak)) void (*nat_switch_hook)(int point);
static const u32 dc_switch_rom[] = { 0x80007080u, 0x8000BD90u, 0x8000FBA0u, 0x80010110u, 0x80008380u, 0x800075E0u, 0x80007440u, 0x80007270u };
static void dc_native_switch(int point)
{
    if (point >= 0 && point < (int)(sizeof dc_switch_rom / sizeof dc_switch_rom[0])) dc_switch_point(dc_switch_rom[point]);
}
__attribute__((weak)) int gc_res_open(const char *dir);           /* game/core/core.c: the resources folder */
__attribute__((weak)) int gc_res_is_open(void);

/* the trampoline of an answered callee: the recorded result into the saved result registers (integer pair, then the first float register) */
void dc_stub_result(u64 *iregs, u64 *fregs)
{
    const DChild *d = g_answered;
    if (!d) return;
    /* the words the recorded call wrote into the original's emulated frame (a local of the caller that the callee was given a pointer to, as vec3_normalize writes the vector in place):
     * the native code has no such frame, its local is where the pointer argument points, so the words go there (the pointer is the argument whose recorded value names the frame word) */
    if (!dc_native_identity && d->nchg) {
        for (u32 i = 0; i < d->nchg; i++) {
            u32 p = d->chg[2 * i];
            if (p < GC_RDRAM_SIZE) continue;
            if (cur && (0x80000000u | p) >= cur->entry_sp) continue;     /* a word of a frame above the call's own (its caller's): no local of the native function holds it */
            /* the pointer argument the word belongs to: of the arguments whose recorded value names the frame at or below the word, the nearest (two out
             * pointers to adjacent locals, race_road_next's branch and point words 4 bytes apart: the second word is the second local, not 4 bytes into the first) */
            int ireg = 0, best_reg = -1;
            u32 best_k = 0, best_base = 0;
            for (u32 k = 0; k < d->nargs && k < PP_MAXARGS; k++) {
                if (d->a[k].k != 'i') continue;      /* the integer arguments take x0, x1, ... in order */
                u32 base = (u32)d->a[k].bits & 0x1fffffffu;
                if (ireg < 8 && arg_is_stack(&d->a[k]) && p >= base && p - base < 512 && (p & 3) == 0 && iregs[ireg] > 0x10000 && (best_reg < 0 || base > best_base)) {
                    best_reg = ireg; best_k = k; best_base = base;
                }
                ireg++;
            }
            if (best_reg >= 0) {
                u32 w = d->chg[2 * i + 1];
                if (d->addr == 0x80007270u && best_k == 1 && p == best_base) {
                    /* osRecvMesg's message word: the native local is an OSMesg, a pointer; the message is the record at the recorded address */
                    void *m = w ? dc_native_host(w) : NULL;
                    if (getenv("DC_ANS_TRACE")) fprintf(stderr, "answer 0x80007270: message 0x%08X -> host %p (s16 %d)\n", w, m, m ? *(const s16 *)m : 0);
                    memcpy((u8 *)(uintptr_t)iregs[best_reg], &m, sizeof m);
                } else {
                    if (getenv("DC_ANS_TRACE")) fprintf(stderr, "answer 0x%08X: frame word 0x%08X=%08X -> argument %u +%u\n", d->addr, 0x80000000u | p, w, best_k, p - best_base);
                    memcpy((u8 *)(uintptr_t)iregs[best_reg] + (p - best_base), &w, 4);
                }
            }
        }
    }
    iregs[0] = g_answered_bytes ? (u64)(uintptr_t)dc_native_bytes((u32)d->ri) : (g_answered_ptr && d->ri) ? (u64)(uintptr_t)dc_native_host((u32)d->ri) : d->ri; iregs[1] = d->ri2;
    /* a recorded result that is an RDRAM address (the blit NewMultiBlit made, a node a loader returned) is the pointer the native code holds: the object of the
     * model at that address (a token where the address is no member boundary, which the export gives back as the same word) */
    if (!g_answered_bytes && !g_answered_ptr && !*answer_type(d->addr) && !dc_native_identity && d->ri >= 0x80000000u && d->ri < 0x80800000u)
        iregs[0] = (u64)(uintptr_t)dc_native_result_ptr(d->ri);
    /* ADDR=u32: the result is a number the native callee returns as recorded (an N64 address the native code keeps as a u32: resource_alloc_init's payload address) */
    if (*answer_type(d->addr) && strcmp(answer_type(d->addr), "u32") && !dc_native_identity) iregs[0] = dc_native_answer_ptr(answer_type(d->addr), d->ri);      /* a pointer result: the native object of the recorded address */
    fregs[0] = d->rd ? d->rd : (u64)d->rf;
}

/* set by a dc-pre statement (dc_text.h: dc_text_prepare_after_font_answers): run once an answered callee's recorded words are applied. The state an answered loader
 * leaves (a font and its texture bank) is the recorded words of the image, which the thunk's own preparation turned into the objects the native code reads before
 * the call; the hook does that again for the words the answer brought in */
void (*dc_answer_hook)(u32 addr);

static int g_callee_depth;
static const DChild *g_real_kid;        /* the recorded call of the real callee now running at depth 1 (DC_RET_TRACE) */
/* a recorded osRecvMesg that received a message: its recorded words hold the message word it stored through its msg argument (changed, or read when it is the message the word held already). The last call of a
 * session's recording of a thread main has none (the thread was still waiting when the session ended); a seed case of tools/native/targeted
 * states its messages, the last one included, and the case parks at the receive after it */
static int recv_delivered(const DChild *d)
{
    u32 m = (u32)d->a[1].bits & 0x1FFFFFFFu;
    if (d->nargs < 2 || !(u32)d->a[1].bits) return 0;
    for (u32 i = 0; i < d->nchg; i++) if (d->chg[2 * i] == m) return 1;
    for (u32 i = 0; i < d->nin; i++) if (d->in[2 * i] == m) return 1;      /* the same message as before: the word read, not changed */
    /* a call that changed no word: a message of a seed log equal to the one before (the reference's record of a perturbed variant keeps no read of the
     * message word of an answered call, at most the queue's count it looked at). A receive the session ended in changed words: the thread's record
     * queued on the message queue as it blocked */
    return d->nchg == 0;
}

int dc_callee_enter(u32 addr)
{
    if (g_perturb_run || !cur) return 0;
    if (getenv("DC_TRACE")) fprintf(stderr, "dc: callee 0x%08X (depth %d, next recorded call %u of %u)\n", addr, g_callee_depth, next_kid, cur->nk);      /* DC_TRACE=1: every trampoline call, for a debugger-less look at a failing case */
    if (g_callee_depth++) return 0;
    skip_direct(addr);
    if (g_park && g_park_jb && next_kid >= cur->nk && addr == 0x80007270u) longjmp(*g_park_jb, 1);
    if (next_kid >= cur->nk) { fail("extra call 0x%08X (recorded %u calls)", addr, cur->nk); return 0; }
    const DChild *d = &cur->kid[next_kid++];
    if (d->addr != addr) { fail("call %u: made 0x%08X, recorded 0x%08X", next_kid - 1, addr, d->addr); return 0; }
    /* a thread main whose recording ends inside a blocking osRecvMesg (the session ended with the thread waiting: the last recorded call, flag OS_MESG_BLOCK):
     * the case ends there. The words the recorded call changed (the original's thread queues, as it blocked) are applied, as for an answered call. */
    if (g_park && g_park_jb && addr == 0x80007270u && next_kid == cur->nk && d->nargs >= 3 && (u32)d->a[2].bits != 0 && !recv_delivered(d)) {
        u32 *ph = malloc(d->nchg * 4 + 4), *va = malloc(d->nchg * 4 + 4);
        u32 np = 0;
        for (u32 i = 0; i < d->nchg; i++)
            if (d->chg[2 * i] < GC_RDRAM_SIZE) { ph[np] = d->chg[2 * i]; va[np] = d->chg[2 * i + 1]; np++; }
        if (np) apply_patch(ph, va, (int)np);
        free(ph); free(va);
        longjmp(*g_park_jb, 1);
    }
    if (is_answer(addr) || is_answer_ptr(addr) || is_answer_bytes(addr)) {
        /* the other threads wrote the words of the child's switch events while it ran; its recorded words are what it left at its exit, later writes
         * of the same words included: the events go first */
        ev_child_answered(next_kid - 1);
        u32 *ph = malloc(d->nchg * 4 + 4), *va = malloc(d->nchg * 4 + 4);
        u32 np = 0;
        for (u32 i = 0; i < d->nchg; i++) {
            u32 p = d->chg[2 * i];
            if (p >= GC_RDRAM_SIZE) continue;       /* a word of the original's emulated frame: the native code has none */
            ph[np] = p; va[np] = d->chg[2 * i + 1]; np++;
        }
        if (getenv("DC_ANS_TRACE")) { fprintf(stderr, "answer 0x%08X: %u words", addr, np); for (u32 q = 0; q < np && q < 12; q++) fprintf(stderr, " %05X=%08X", ph[q], va[q]); fprintf(stderr, "\n"); }   /* DC_ANS_TRACE=1: what an answered callee applies */
        if (np) apply_patch(ph, va, (int)np);
        free(ph); free(va);
        if (dc_answer_hook && !dc_native_identity) dc_answer_hook(addr);
        g_answered = d;
        g_answered_ptr = is_answer_ptr(addr);
        g_answered_bytes = is_answer_bytes(addr);
        g_real_kid = NULL;
        return 1;
    }
    g_real_kid = d;
    return 0;
}
void dc_callee_leave(void) { if (g_callee_depth > 0) g_callee_depth--; }
const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi)
{
    *n = 0;
    if (g_callee_depth < 1 || !g_real_kid || !cur || !next_kid) return NULL;
    u32 k = orig_of(next_kid - 1);
    for (u32 e = 0; e < cur->nev; e++) {         /* another thread's writes of the range at a switch point of the call: those are the range's words, not the call's */
        if (cur->ev[e].child != k) continue;
        for (u32 i = 0; i < cur->ev[e].n; i++) if (cur->ev[e].w[2 * i] >= lo && cur->ev[e].w[2 * i] < hi) return NULL;
    }
    *n = g_real_kid->nchg;
    return g_real_kid->chg;
}
/* a PIF read (__osSiRawStartDma 0x8000E4B0 with OS_READ) that the native code makes outside a trampoline (the kernel port of boot_pfs_rom.c calls it
 * directly) in a recording without SI answer events: the n-th such read is the n-th OS_READ call 0x8000E4B0 of the recorded call log, and the words it changed
 * in [lo, hi) are the PIF's answer (the SI DMA copied the PIF RAM into the buffer inside that call). NULL: none (the read is not in the log) */
const u32 *dc_si_recorded_read(u32 *n, u32 lo, u32 hi)
{
    u32 seen = 0;
    *n = 0;
    if (!cur || !g_in_call || g_callee_depth >= 1) return NULL;
    for (u32 k = 0; k < cur->nk; k++) {
        const DChild *d = &cur->kid[k];
        if (d->addr != 0x8000E4B0u || d->nargs < 1 || (u32)d->a[0].bits != 0) continue;
        if (seen++ != g_si_rec) continue;
        g_si_rec++;
        for (u32 i = 0; i < d->nchg; i++) if (d->chg[2 * i] >= lo && d->chg[2 * i] < hi) { *n = d->nchg; return d->chg; }
        return NULL;
    }
    return NULL;
}
/* the trampoline of a callee that ran, before dc_callee_leave: its integer result. DC_RET_TRACE=1 prints what a real callee the function under test made returned
 * next to what the recording says it returned (a case whose callee log states a result the real callee does not give) */
void dc_callee_result(u64 ret)
{
    if (g_callee_depth != 1 || !g_real_kid || !getenv("DC_RET_TRACE")) return;
    const DChild *d = g_real_kid;
    g_real_kid = NULL;
    fprintf(stderr, "dc: real callee 0x%08X args", d->addr);
    for (u32 k = 0; k < d->nargs && k < PP_MAXARGS; k++) fprintf(stderr, " %08X", (u32)d->a[k].bits);
    fprintf(stderr, " returned %08X, recorded %08X; recorded changed words %u\n", (u32)ret, (u32)d->ri, d->nchg);
}

static int g_inl_depth;      /* > 0 while the reference of --perturb runs an inline callee: the registry calls it makes run for real */

/* Callbacks: an address that a member of the state holds as a function pointer (Blit.anim_func, Sprite.draw and the like), not a call the compiled file makes by name. The original
 * called them through the registry, so the recording holds the call. The state import gives such a member a stub instead of the native function (nat_callback_override,
 * native_ser.c) when the callback is answered (dc-answer) or the recorded call log of the case names its address. A call of the stub is checked against the next recorded call like a
 * trampoline's (address and order); an answered callback gets the recorded words and result, any other runs the native function, as a trampoline runs a real callee. Called from inside
 * a real callee (depth > 0) the stub only runs the native function. Stubs pass six integer argument registers and return an integer register: the callbacks of the state take pointers
 * and integers and return int or nothing. */
#define DC_NSTUB 128
typedef void (*DcAnyFn)(void);
__attribute__((weak)) void nat_callbacks_override_set(DcAnyFn (*of)(u32, DcAnyFn), u32 (*addr_of)(DcAnyFn)) { (void)of; (void)addr_of; }       /* native_ser.c's replaces it */
static u32 g_stub_addr[DC_NSTUB]; static DcAnyFn g_stub_real[DC_NSTUB]; static int g_nstub;
static u64 dc_stub_run(int k, u64 a0, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5)
{
    int answered = dc_callee_enter(g_stub_addr[k]);
    if (answered) {
        u64 ir[2] = {0, 0}, fr[2] = {0, 0};
        dc_stub_result(ir, fr);
        dc_callee_leave();
        return ir[0];
    }
    u64 r = ((u64 (*)(u64, u64, u64, u64, u64, u64))g_stub_real[k])(a0, a1, a2, a3, a4, a5);
    dc_callee_result(r);
    dc_callee_leave();
    return r;
}
#define DC_STUB(k) static u64 dc_stub_##k(u64 a0, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5) { return dc_stub_run(k, a0, a1, a2, a3, a4, a5); }
DC_STUB(0) DC_STUB(1) DC_STUB(2) DC_STUB(3) DC_STUB(4) DC_STUB(5) DC_STUB(6) DC_STUB(7)
DC_STUB(8) DC_STUB(9) DC_STUB(10) DC_STUB(11) DC_STUB(12) DC_STUB(13) DC_STUB(14) DC_STUB(15)
DC_STUB(16) DC_STUB(17) DC_STUB(18) DC_STUB(19) DC_STUB(20) DC_STUB(21) DC_STUB(22) DC_STUB(23)
DC_STUB(24) DC_STUB(25) DC_STUB(26) DC_STUB(27) DC_STUB(28) DC_STUB(29) DC_STUB(30) DC_STUB(31)
DC_STUB(32) DC_STUB(33) DC_STUB(34) DC_STUB(35) DC_STUB(36) DC_STUB(37) DC_STUB(38) DC_STUB(39)
DC_STUB(40) DC_STUB(41) DC_STUB(42) DC_STUB(43) DC_STUB(44) DC_STUB(45) DC_STUB(46) DC_STUB(47)
DC_STUB(48) DC_STUB(49) DC_STUB(50) DC_STUB(51) DC_STUB(52) DC_STUB(53) DC_STUB(54) DC_STUB(55)
DC_STUB(56) DC_STUB(57) DC_STUB(58) DC_STUB(59) DC_STUB(60) DC_STUB(61) DC_STUB(62) DC_STUB(63)
DC_STUB(64) DC_STUB(65) DC_STUB(66) DC_STUB(67) DC_STUB(68) DC_STUB(69) DC_STUB(70) DC_STUB(71)
DC_STUB(72) DC_STUB(73) DC_STUB(74) DC_STUB(75) DC_STUB(76) DC_STUB(77) DC_STUB(78) DC_STUB(79)
DC_STUB(80) DC_STUB(81) DC_STUB(82) DC_STUB(83) DC_STUB(84) DC_STUB(85) DC_STUB(86) DC_STUB(87)
DC_STUB(88) DC_STUB(89) DC_STUB(90) DC_STUB(91) DC_STUB(92) DC_STUB(93) DC_STUB(94) DC_STUB(95)
DC_STUB(96) DC_STUB(97) DC_STUB(98) DC_STUB(99) DC_STUB(100) DC_STUB(101) DC_STUB(102) DC_STUB(103)
DC_STUB(104) DC_STUB(105) DC_STUB(106) DC_STUB(107) DC_STUB(108) DC_STUB(109) DC_STUB(110) DC_STUB(111)
DC_STUB(112) DC_STUB(113) DC_STUB(114) DC_STUB(115) DC_STUB(116) DC_STUB(117) DC_STUB(118) DC_STUB(119)
DC_STUB(120) DC_STUB(121) DC_STUB(122) DC_STUB(123) DC_STUB(124) DC_STUB(125) DC_STUB(126) DC_STUB(127)
static DcAnyFn const g_stub_fn[DC_NSTUB] = {
    (DcAnyFn)dc_stub_0, (DcAnyFn)dc_stub_1, (DcAnyFn)dc_stub_2, (DcAnyFn)dc_stub_3, (DcAnyFn)dc_stub_4, (DcAnyFn)dc_stub_5, (DcAnyFn)dc_stub_6, (DcAnyFn)dc_stub_7,
    (DcAnyFn)dc_stub_8, (DcAnyFn)dc_stub_9, (DcAnyFn)dc_stub_10, (DcAnyFn)dc_stub_11, (DcAnyFn)dc_stub_12, (DcAnyFn)dc_stub_13, (DcAnyFn)dc_stub_14, (DcAnyFn)dc_stub_15,
    (DcAnyFn)dc_stub_16, (DcAnyFn)dc_stub_17, (DcAnyFn)dc_stub_18, (DcAnyFn)dc_stub_19, (DcAnyFn)dc_stub_20, (DcAnyFn)dc_stub_21, (DcAnyFn)dc_stub_22, (DcAnyFn)dc_stub_23,
    (DcAnyFn)dc_stub_24, (DcAnyFn)dc_stub_25, (DcAnyFn)dc_stub_26, (DcAnyFn)dc_stub_27, (DcAnyFn)dc_stub_28, (DcAnyFn)dc_stub_29, (DcAnyFn)dc_stub_30, (DcAnyFn)dc_stub_31,
    (DcAnyFn)dc_stub_32, (DcAnyFn)dc_stub_33, (DcAnyFn)dc_stub_34, (DcAnyFn)dc_stub_35, (DcAnyFn)dc_stub_36, (DcAnyFn)dc_stub_37, (DcAnyFn)dc_stub_38, (DcAnyFn)dc_stub_39,
    (DcAnyFn)dc_stub_40, (DcAnyFn)dc_stub_41, (DcAnyFn)dc_stub_42, (DcAnyFn)dc_stub_43, (DcAnyFn)dc_stub_44, (DcAnyFn)dc_stub_45, (DcAnyFn)dc_stub_46, (DcAnyFn)dc_stub_47,
    (DcAnyFn)dc_stub_48, (DcAnyFn)dc_stub_49, (DcAnyFn)dc_stub_50, (DcAnyFn)dc_stub_51, (DcAnyFn)dc_stub_52, (DcAnyFn)dc_stub_53, (DcAnyFn)dc_stub_54, (DcAnyFn)dc_stub_55,
    (DcAnyFn)dc_stub_56, (DcAnyFn)dc_stub_57, (DcAnyFn)dc_stub_58, (DcAnyFn)dc_stub_59, (DcAnyFn)dc_stub_60, (DcAnyFn)dc_stub_61, (DcAnyFn)dc_stub_62, (DcAnyFn)dc_stub_63,
    (DcAnyFn)dc_stub_64, (DcAnyFn)dc_stub_65, (DcAnyFn)dc_stub_66, (DcAnyFn)dc_stub_67, (DcAnyFn)dc_stub_68, (DcAnyFn)dc_stub_69, (DcAnyFn)dc_stub_70, (DcAnyFn)dc_stub_71,
    (DcAnyFn)dc_stub_72, (DcAnyFn)dc_stub_73, (DcAnyFn)dc_stub_74, (DcAnyFn)dc_stub_75, (DcAnyFn)dc_stub_76, (DcAnyFn)dc_stub_77, (DcAnyFn)dc_stub_78, (DcAnyFn)dc_stub_79,
    (DcAnyFn)dc_stub_80, (DcAnyFn)dc_stub_81, (DcAnyFn)dc_stub_82, (DcAnyFn)dc_stub_83, (DcAnyFn)dc_stub_84, (DcAnyFn)dc_stub_85, (DcAnyFn)dc_stub_86, (DcAnyFn)dc_stub_87,
    (DcAnyFn)dc_stub_88, (DcAnyFn)dc_stub_89, (DcAnyFn)dc_stub_90, (DcAnyFn)dc_stub_91, (DcAnyFn)dc_stub_92, (DcAnyFn)dc_stub_93, (DcAnyFn)dc_stub_94, (DcAnyFn)dc_stub_95,
    (DcAnyFn)dc_stub_96, (DcAnyFn)dc_stub_97, (DcAnyFn)dc_stub_98, (DcAnyFn)dc_stub_99, (DcAnyFn)dc_stub_100, (DcAnyFn)dc_stub_101, (DcAnyFn)dc_stub_102, (DcAnyFn)dc_stub_103,
    (DcAnyFn)dc_stub_104, (DcAnyFn)dc_stub_105, (DcAnyFn)dc_stub_106, (DcAnyFn)dc_stub_107, (DcAnyFn)dc_stub_108, (DcAnyFn)dc_stub_109, (DcAnyFn)dc_stub_110, (DcAnyFn)dc_stub_111,
    (DcAnyFn)dc_stub_112, (DcAnyFn)dc_stub_113, (DcAnyFn)dc_stub_114, (DcAnyFn)dc_stub_115, (DcAnyFn)dc_stub_116, (DcAnyFn)dc_stub_117, (DcAnyFn)dc_stub_118, (DcAnyFn)dc_stub_119,
    (DcAnyFn)dc_stub_120, (DcAnyFn)dc_stub_121, (DcAnyFn)dc_stub_122, (DcAnyFn)dc_stub_123, (DcAnyFn)dc_stub_124, (DcAnyFn)dc_stub_125, (DcAnyFn)dc_stub_126, (DcAnyFn)dc_stub_127,
};
static int dc_has_stub(u32 a) { for (int i = 0; i < g_nstub; i++) if (g_stub_addr[i] == a) return 1; return 0; }
/* --callback ADDR,...: callbacks reached through a function pointer of the state (dc-callback in tools/native/dc_headers.tsv) that run for real. Their stub checks
 * the call against the next recorded call (address and order), as a trampoline does for a direct callee, then runs the native function; its writes are compared
 * with the recorded words like those of any callee that runs */
static u32 g_cbk[64]; static int g_ncbk;
static void parse_callback(const char *s)
{
    while (*s && g_ncbk < 64) { char *e; g_cbk[g_ncbk++] = (u32)strtoul(s, &e, 16); s = *e == ',' ? e + 1 : e; if (e == s && *s) break; }
}
static int is_callback(u32 a) { for (int i = 0; i < g_ncbk; i++) if (g_cbk[i] == a) return 1; return 0; }
static DcAnyFn dc_callback_override(u32 addr, DcAnyFn real)
{
    if (g_perturb_run || !(is_answer(addr) || is_callback(addr) || case_calls(addr))) return NULL;
    for (int i = 0; i < g_nstub; i++) if (g_stub_addr[i] == addr) return g_stub_fn[i];
    if (g_nstub >= DC_NSTUB) return NULL;
    g_stub_addr[g_nstub] = addr; g_stub_real[g_nstub] = real;
    return g_stub_fn[g_nstub++];
}
static u32 dc_callback_addr_override(DcAnyFn fn)
{
    for (int i = 0; i < g_nstub; i++) if (g_stub_fn[i] == fn) return g_stub_addr[i];
    return 0;
}
/* the answered addresses that members of the state hold as function pointers get their stubs when the state import makes them (called once the options are parsed) */
static void install_callback_stubs(void)
{
    if (dc_native_identity) return;
    nat_callbacks_override_set(dc_callback_override, dc_callback_addr_override);
}

/* DC_REF_REAL_CALLEES=1 (the reference run of tools/native/targeted/seed_cases.py): every callee runs for real, from the reference ports linked into the
 * build (dc.py links the port of every callee, and of every callee those make, until none is missing), so the record the reference writes holds the
 * callee results and writes the real callees give for the case's inputs; the callee log of the seed is not consulted. A call that has no port linked is
 * printed as `REFREAL-MISSING 0xADDR` (dc.py adds the port and runs again) and fails the case. DC_REF_LOG_ANSWER=ADDR,..: callees that have no reference
 * port at all; their call is answered from the next entry of the seed's log with that address, as before, and dc.py reports them. */
static u32 g_real_top;          /* the callee of the function under test that is running for real (0: none), for the message of a fault inside it */
static u32 g_logans[64]; static int g_nlogans;
static int is_logans(u32 a) { for (int i = 0; i < g_nlogans; i++) if (g_logans[i] == a) return 1; return 0; }
/* DC_REF_NOP=ADDR,..: the OS functions the reference game runs as no-ops (the t_nop rows of its boot/boot_os.c table: the cache operations, osSpTaskYield);
 * a real callee's call of one does what the reference game does: nothing */
static u32 g_refnop[16]; static int g_nrefnop;
static int is_refnop(u32 a) { for (int i = 0; i < g_nrefnop; i++) if (g_refnop[i] == a) return 1; return 0; }
/* osCreateThread 0x80006F30 (t, id, entry, arg, sp, pri) of a real callee: the stores the reference game makes into the thread record and the active queue
 * (boot/boot_os.c k_create_thread of the reference). The host thread the reference game also makes has no counterpart here: the harness runs one thread,
 * and what the created thread does later reaches a recording as switch events. */
static void ref_create_thread(const PPArg *a)
{
    u32 t = a[0].v.i, entry = a[2].v.i, arg = a[3].v.i, sp = a[4].v.i;
    s32 id = (s32)a[1].v.i, pri = (s32)a[5].v.i;
    pp_st_s32(t + 0x14, id);
    pp_st_s32(t + 0x04, pri);
    pp_st_u32(t + 0x00, 0);
    pp_st_u32(t + 0x08, 0);
    pp_st_u32(t + 0x11C, entry);
    pp_st_s32(t + 0x38, (s32)arg >> 31); pp_st_u32(t + 0x3C, arg);
    pp_st_s32(t + 0xF0, ((s32)sp >> 31) - (sp < 16u));
    pp_st_u32(t + 0xF4, sp - 16);
    pp_st_s32(t + 0x100, -1); pp_st_u32(t + 0x104, 0x8000D298u);
    pp_st_u32(t + 0x118, 0xFF03u);
    pp_st_u32(t + 0x128, (0x003FFF01u & 0x003F0000u) >> 16);
    pp_st_u32(t + 0x12C, 0x01000800u);
    pp_st_u32(t + 0x18, 0);
    pp_st_u16(t + 0x10, 1);
    pp_st_u16(t + 0x12, 0);
    pp_st_u32(t + 0x0C, pp_ld_u32(0x8002C3DCu));         /* __osActiveQueue */
    pp_st_u32(0x8002C3DCu, t);
}
/* the host shim table of the reference (runtime/shims/shims.c of the reference tree; tools/native/harness/shims/shims.c here: the OS, libultra and libc functions the reference has no port of; production reaches them through
 * pp_unported_call). Linked into the reference build of DC_REF_REAL_CALLEES; the layout is PPShim of runtime/shims/pp_shims.h. */
typedef struct { u32 addr; const char *name, *identity; char klass; const PPPortInfo *info; PPRet (*vfn)(int, const char *, const PPArg *); } DcShim;
extern const DcShim *pp_shim_lookup(u32 addr) __attribute__((weak));
/* DC_PAD_MASK=0xM (the seed generator, tools/native/targeted/seed_cases.py): the controllers the reference's PIF reports are the bits of M (channel i present
 * when bit i is set) instead of the four its PIF model always has. __osSiRawStartDma 0x8000E4B0 is answered here: OS_WRITE (1) takes the 64-byte command
 * block from the buffer, OS_READ (0) runs it and writes the answers back. Joybus as boot/boot_os.c pif_run: 0x00 skip channel, 0xFF padding, 0xFE end,
 * else tx and rx counts, tx command bytes, rx answer bytes; status (0x00 / 0xFF) -> {0x05, 0x00, 0x02} (a standard controller, no accessory, as the
 * session images hold), read (0x01) -> four zero bytes, no device or any other command: rx byte |= 0x80; byte 63 cleared. */
static u8 g_ref_pif[64];
/* a message into an OSMesgQueue of the identity state (validCount +8, first +12, msgCount +16, msg +20), as the reference's interrupt handler sends it */
static void ref_post_mesg(u32 q, u32 msg)
{
    if (!q) return;
    s32 valid = (s32)pp_ld_u32(q + 8), first = (s32)pp_ld_u32(q + 12), count = (s32)pp_ld_u32(q + 16);
    if (count > 0 && valid < count) {
        pp_st_u32(pp_ld_u32(q + 20) + 4u * (u32)((first + valid) % count), msg);
        pp_st_u32(q + 8, (u32)(valid + 1));
    }
}

static int ref_pif_answer(u32 addr, int n, const PPArg *args, PPRet *r)
{
    const char *m = getenv("DC_PAD_MASK");
    /* osSetTimer 0x8000E3D0 (timer, countdown, interval, mq, msg; the 64-bit times as register pairs: 8 words) of osContInit's 500 ms power-on wait: the
     * reference run has no timer interrupt and no other thread, so the timer fires at once: its message goes to its queue, as the interrupt handler would
     * send it when the countdown ends (the timer list is not touched: the timer is gone once it fired) */
    if (m && addr == 0x8000E3D0u && n >= 8) {
        ref_post_mesg(args[6].v.i, args[7].v.i);
        memset(r, 0, sizeof *r);
        return 1;
    }
    if (!m || addr != 0x8000E4B0u || n < 2) return 0;
    u32 mask = (u32)strtoul(m, NULL, 0), buf = args[1].v.i;
    if (args[0].v.i == 1) {
        for (int i = 0; i < 64; i++) g_ref_pif[i] = pp_ld_u8(buf + (u32)i);
    } else {
        int ch = 0;
        for (int i = 0; i < 63 && ch < 6;) {
            u8 b = g_ref_pif[i];
            if (b == 0xFE) break;
            if (b == 0xFF) { i++; continue; }
            if (b == 0x00) { ch++; i++; continue; }
            int tx = b & 0x3F, rx = g_ref_pif[i + 1] & 0x3F;
            if (i + 2 + tx + rx > 63) break;
            u8 *cmd = &g_ref_pif[i + 2], *res = &g_ref_pif[i + 2 + tx];
            int present = ch < 4 && ((mask >> ch) & 1u);
            if (!present) g_ref_pif[i + 1] |= 0x80;
            else if ((cmd[0] == 0x00 || cmd[0] == 0xFF) && rx >= 3) { res[0] = 0x05; res[1] = 0x00; res[2] = 0x02; }
            else if (cmd[0] == 0x01 && rx >= 4) { res[0] = res[1] = res[2] = res[3] = 0; }
            else g_ref_pif[i + 1] |= 0x80;
            i += 2 + tx + rx;
            ch++;
        }
        g_ref_pif[63] = 0;
        for (int i = 0; i < 64; i++) pp_st_u8(buf + (u32)i, g_ref_pif[i]);
    }
    {   /* the SI interrupt that follows the transfer: the message osSetEventMesg(OS_EVENT_SI, ...) registered (osEventStateTab[5], 0x80036738) goes to its
         * queue, as the reference's interrupt handler sends it (OSMesgQueue: validCount +8, first +12, msgCount +16, msg +20) */
        ref_post_mesg(pp_ld_u32(0x80036738u), pp_ld_u32(0x8003673Cu));
    }
    memset(r, 0, sizeof *r);
    return 1;
}

static PPRet ref_real_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args, int *handled)
{
    PPRet r; memset(&r, 0, sizeof r);
    const PPPortInfo *p = dc_find(addr);
    *handled = 1;
    if (g_real_depth == 0 && cur) {       /* a call of the function under test itself: the recorded call it is (the first of its address not yet passed) */
        u32 k = g_ref_next;
        while (k < cur->nk && cur->kid[k].addr != addr) k++;
        if (k < cur->nk) { g_ref_child = k; g_ref_next = k + 1; } else g_ref_child = 0xFFFFFFFFu;
    }
    if (g_real_depth > 0 && ref_pif_answer(addr, n, args, &r)) return r;      /* DC_PAD_MASK: the PIF of the seed's pad set */
    /* answered from the seed's log: no reference port, or `dc-ref-answer:` although it has one. A receive on a queue that holds a message (a lock that
     * is free) does not wait for another thread: it runs */
    if (g_real_depth == 0 && is_logans(addr) && !(addr == 0x80007270u && n >= 1 && pp_ld_s32(args[0].v.i + 8) > 0)) {
        while (next_kid < cur->nk && cur->kid[next_kid].addr != addr) next_kid++;
        /* a thread main's blocking receive after the last message of the log (dc-park): the thread would wait from here on, the case ends */
        if (next_kid >= cur->nk && addr == 0x80007270u && g_park && g_park_jb && n >= 3 && args[2].v.i != 0) longjmp(*g_park_jb, 1);
        if (next_kid >= cur->nk) { fail("call 0x%08X %s (answered from the seed's log): the seed's log has no call of it left", addr, label ? label : "?"); return r; }
        *handled = 0;
        return r;
    }
    /* a thread main of the reference parks at a receive on an empty queue that no recorded message ends (dc-park): the case ends there, as for its own
     * call, before the kernel's receive would wait for a thread the harness does not run */
    if (addr == 0x80007270u && g_park && g_park_jb && n >= 3 && args[2].v.i != 0 && pp_ld_s32(args[0].v.i + 8) == 0 && !(cur && cur->nev)) longjmp(*g_park_jb, 1);
    if (p) {
        if (!g_real_depth) g_real_top = addr;
        g_real_depth++; pp_call_nargs = n; r = pp_run_port(p, args); g_real_depth--;
        if (!g_real_depth) g_real_top = 0;
        return r;
    }
    const DcShim *sh = pp_shim_lookup ? pp_shim_lookup(addr) : NULL;
    if (sh && (sh->vfn || sh->info)) {
        static u32 said[64]; static int nsaid; int k;
        for (k = 0; k < nsaid && said[k] != addr; k++) {}
        if (k == nsaid && nsaid < 64) { said[nsaid++] = addr; printf("REFREAL-SHIM 0x%08X %s %c\n", addr, sh->name, sh->klass); fflush(stdout); }
        if (!g_real_depth) g_real_top = addr;
        g_real_depth++; pp_call_nargs = n;
        r = sh->vfn ? sh->vfn(n, sig, args) : pp_run_port(sh->info, args);
        g_real_depth--;
        if (is_switch_addr(addr)) dc_switch_point(addr);
        if (!g_real_depth) g_real_top = 0;
        return r;
    }
    if (is_refnop(addr)) return r;
    if (addr == 0x80006F30u && g_real_depth > 0) { ref_create_thread(args); return r; }
    {   /* once per address and process: a real callee that loops over a missing call (inpSetMidiCtrl under s3d_fx_params_set) printed the line until the
         * case's time limit, gigabytes that dc.py holds in memory (capture_output) */
        static u32 said[64]; static int nsaid; int k;
        for (k = 0; k < nsaid && said[k] != addr; k++) {}
        if (k == nsaid && nsaid < 64) { said[nsaid++] = addr; printf("REFREAL-MISSING 0x%08X %s\n", addr, label ? label : "?"); fflush(stdout); }
    }
    fail("%s registry call 0x%08X %s: the reference build has no port for it", g_real_depth ? "a real callee's" : "the", addr, label ? label : "?");
    return r;
}

/* --- perturbation engine (the reference run of --perturb) ---------------------------------------------------------------------------------------
 * (c) g_ref_direct_depth: > 0 while the reference runs a `dc-direct` callee for real; the registry calls that callee makes are its own (the recording
 *     lists the callee as one call, as the native side logs it at depth 0 only), so they run for real and are not checked against the log.
 * (a) g_seed_pre: the value each word an answered callee changed had just before that call in the seed case itself (the reference runs the seed first,
 *     in capture mode). An answered callee's recorded word is applied only on the bytes the callee changed in the seed (recorded value != seed pre-call
 *     value); the other bytes keep the variant's value. The recorder logs whole words, so applying the recorded word whole reverted the variant's change of
 *     a neighbouring byte that the callee never wrote (text_font_set's font byte and the byte after it, blit_hide_set's hide byte and the alpha / flip
 *     bytes of the same Blit word).
 * (b) a variant that changed at entry a word an answered callee wrote in the seed is dropped: the callee may have read the word before writing it
 *     (ui.draw_mode, ui_textlut_state), or written a byte to the value it already held (blit_hide_set: the alpha byte of the hide word), which the
 *     recording cannot show; the reference cannot know what the real callee writes for the variant's value. */
static int g_ref_direct_depth;
typedef struct { u32 kid, phys, pre; } SeedPre;
static SeedPre *g_seed_pre; static u32 g_nseed_pre, g_capseed_pre;
static int g_seed_capture;                  /* 1: the reference runs the seed case to capture g_seed_pre (written to fd 4) */
static const DCase *g_seed;                 /* the seed of the variant being run (its entry words) */
static int seed_pre_find(u32 kid, u32 phys, u32 *pre)
{
    for (u32 i = 0; i < g_nseed_pre; i++) if (g_seed_pre[i].kid == kid && g_seed_pre[i].phys == phys) { *pre = g_seed_pre[i].pre; return 1; }
    return 0;
}
static int seed_entry_word(u32 phys, u32 *v)
{
    if (!g_seed) return 0;
    for (u32 j = 0; j < g_seed->nw; j++) if (g_seed->w[3 * j] == phys) { *v = g_seed->w[3 * j + 1]; return 1; }
    return 0;
}

/* the harness's pp_unported_call: every call the function under test makes lands here (pp_prefer_ports = 0) */
PPRet dc_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)sig;
    if (g_perturb_run && g_ref_real) {
        int handled;
        r = ref_real_call(addr, sig, label, n, args, &handled);
        if (handled) return r;
    }
    if (g_perturb_run && is_inl(addr)) {      /* the reference runs the callee for real, as the native code does: its result follows the variant's inputs */
        const PPArg *aa = args;
        const PPPortInfo *pi = dc_find(addr);
        if (pi && g_inl_depth > 0) {          /* made by an inline callee the reference is running (vsprintf's memcpy and strlen): run for real, not part of the log */
            PPRet ir; g_inl_depth++; ir = pp_run_port(pi, aa); g_inl_depth--; return ir;
        }
        if (pi && next_kid < cur->nk && cur->kid[next_kid].addr == addr) { PPRet ir; next_kid++; g_inl_depth++; ir = pp_run_port(pi, aa); g_inl_depth--; return ir; }
        /* a seed that lists no call of an inline callee (a targeted case of a function that calls memcpy any number of times): the reference runs it for real too */
        if (pi && getenv("DC_PERTURB_EXACT")) return pp_run_port(pi, aa);
    }
    if (g_perturb_run && g_ref_direct_depth > 0) {     /* (c) made by a direct callee the reference is running: its own call, not in the log */
        const PPPortInfo *p = dc_find(addr);
        if (p) { PPRet dr; pp_call_nargs = n; g_ref_direct_depth++; dr = pp_run_port(p, args); g_ref_direct_depth--; return dr; }
    }
    if (g_perturb_run && is_direct(addr)) {     /* the reference runs a direct callee for real: a variant's callee results follow its inputs */
        const PPPortInfo *p = dc_find(addr);
        if (p) { PPRet dr; pp_call_nargs = n; g_ref_direct_depth++; dr = pp_run_port(p, args); g_ref_direct_depth--; return dr; }
    }
    if (!g_perturb_run && is_direct(addr)) {    /* a registry call into a callee the file declares `dc-direct`: made by a direct callee, whose own calls are not in the log;
                                                 * the callee is linked (the declaration names its file), so it runs for real, as the reference does */
        const PPPortInfo *p = dc_find(addr);
        if (p) { pp_call_nargs = n; return pp_run_port(p, args); }
    }
    if (!g_perturb_run && g_callee_depth > 0) {     /* made by a real callee, not by the function under test */
        const PPPortInfo *p = dc_find(addr);
        if (p) { pp_call_nargs = n; return pp_run_port(p, args); }
        fail("real callee made the registry call 0x%08X %s, which the harness has no entry for", addr, label ? label : "?");
        return r;
    }
    skip_direct(addr);
    if (g_park && g_park_jb && next_kid >= cur->nk && addr == 0x80007270u && n >= 3 && args[2].v.i != 0) longjmp(*g_park_jb, 1);
    if (next_kid >= cur->nk) { fail("extra call %s 0x%08X (recorded %u calls)", label ? label : "?", addr, cur->nk); return r; }
    const DChild *d = &cur->kid[next_kid++];
    if (d->addr != addr) { fail("call %u: made 0x%08X %s, recorded 0x%08X", next_kid - 1, addr, label ? label : "?", d->addr); }
    else if ((u32)n != d->nargs) fail("call %u 0x%08X: %d arguments, recorded %u", next_kid - 1, addr, n, d->nargs);
    else for (int i = 0; i < n; i++) if (!args_equal(d->a, (u32)i, &args[i])) {
        if (args[i].k == 'i') fail("call %u 0x%08X arg %d: made 0x%X, recorded 0x%llX", next_kid - 1, addr, i, args[i].v.i, (unsigned long long)d->a[i].bits);
        else fail("call %u 0x%08X arg %d (%c): differs from the recording", next_kid - 1, addr, i, args[i].k);
    }
    if (d->nin) {      /* what the callee read must be what the original left there */
        const u8 *sr = gc_rdram, *ss = pp_scratch; u8 *tr = NULL, *ts = NULL;
        if (!dc_native_identity) {
            tr = malloc(GC_RDRAM_SIZE); ts = malloc(PP_SCRATCH_SIZE);
            memcpy(tr, gc_rdram, GC_RDRAM_SIZE); memcpy(ts, pp_scratch, PP_SCRATCH_SIZE);
            dc_native_export(tr, ts); sr = tr; ss = ts;
        }
        int shown = 0;
        for (u32 i = 0; i < d->nin; i++) {
            u32 p = d->in[2 * i], want = d->in[2 * i + 1];
            u32 got = peek_word(sr, ss, p);
            if (!dc_native_identity && p >= GC_RDRAM_SIZE && 0x80000000u + p < cur->entry_sp && !stage_is_marked(p)) {   /* the caller's own emulated frame (a word the native function staged is compared) */
                /* DC_FRAME_IN=1: a frame word the native code itself wrote (it differs from the case's entry value: a slot of audio/nat_frame.h
                 * that carries an argument to a callee not converted yet), or that the original left different from its entry value, must
                 * be what the original left there; a word the native code did not change and the original did not either is skipped (the
                 * native code has no frame and the entry value is not the original's pre-call value). */
                u32 entry = got; int has = 0;
                for (u32 k = 0; k < cur->nw; k++) if (cur->w[3 * k] == p) { entry = cur->w[3 * k + 1]; has = 1; break; }
                if (!getenv("DC_FRAME_IN") || (got == peek_word(g_prer, g_pres, p) && !(has && want != entry))) continue;
            }
            if (got != want && shown++ < 3) fail("call %u 0x%08X reads word 0x%08X = %08X, recorded %08X", next_kid - 1, addr, 0x80000000u | p, got, want);
        }
        free(tr); free(ts);
    }
    if (g_perturb_run)      /* the reference answers the callee from the recording: the words the callee read are read here, so the variant's record holds them too */
        for (u32 i = 0; i < d->nin; i++)
            if (d->in[2 * i] < GC_RDRAM_SIZE) (void)pp_ld_u32(0x80000000u | d->in[2 * i]);
    ev_child_answered(next_kid - 1);      /* the child's switch events, then its recorded words (its exit values) */
    if (d->nchg) {
        u32 *ph = malloc(d->nchg * 4), *va = malloc(d->nchg * 4);
        u32 np = 0;
        for (u32 i = 0; i < d->nchg; i++) {
            u32 p = d->chg[2 * i], v = d->chg[2 * i + 1];
            if (!dc_native_identity && p >= GC_RDRAM_SIZE && p < GC_RDRAM_SIZE + 0x40000u && (u32)n == d->nargs) {
                /* a word the callee wrote into the original's frame: when the converted function passed a local (a pseudo address instead of the
                 * recorded stack address) the word belongs to that local, at the same offset from the recorded argument it was reached through */
                int best = -1; u32 bbase = 0;
                for (int j = 0; j < n; j++) {
                    u32 base = (u32)d->a[j].bits & 0x1FFFFFFFu;
                    if (arg_is_stack(&d->a[j]) && args[j].k == 'i' && args[j].v.i != (u32)d->a[j].bits && base <= p && (best < 0 || base > bbase) && p - base < 0x400u) { best = j; bbase = base; }
                }
                if (best >= 0) { dc_native_poke_local(args[best].v.i + (p - bbase), v); continue; }
            }
            if (g_perturb_run && p < GC_RDRAM_SIZE) {
                u32 kid = (u32)(d - cur->kid), cur_v = peek_word(gc_rdram, pp_scratch, p), pre;
                if (g_seed_capture) {       /* (a) the seed run: the word's value just before the call */
                    SeedPre sp = { kid, p, cur_v };
                    (void)!write(4, &sp, sizeof sp);
                } else if (seed_pre_find(kid, p, &pre)) {
                    u32 mask = 0, se;
                    for (int b = 0; b < 4; b++) if (((v ^ pre) >> (8 * b)) & 0xFFu) mask |= 0xFFu << (8 * b);
                    if (seed_entry_word(p, &se)) {       /* (b) a word the variant changed at entry that the answered callee wrote in the seed */
                        u32 vent = se;
                        for (u32 j = 0; j < cur->nw; j++) if (cur->w[3 * j] == p) { vent = cur->w[3 * j + 1]; break; }
                        if (vent != se) fail("perturbed word 0x%08X: the answered call %u 0x%08X wrote it in the seed", 0x80000000u | p, kid, d->addr);
                    }
                    v = (cur_v & ~mask) | (v & mask);
                }
            }
            ph[np] = p; va[np] = v; np++;
        }
        if (np) apply_patch(ph, va, (int)np);
        free(ph); free(va);
    }
    r.i = d->ri; r.i2 = d->ri2; memcpy(&r.f, &d->rf, 4); memcpy(&r.d, &d->rd, 8);
    return r;
}

/* dc_seed_word(n64, v): a word the native code reads that the recording does not hold (the size of a heap block it asks for: the original wrote the block
 * without knowing it). A `dc-pre:` statement of the function calls it after the import: the word goes into the native state and into the image the stray
 * check compares with. A word the recording holds is left as recorded (returns 0): the native code reads the value the original saw. Nothing is left out of
 * any comparison. */
int dc_seed_word(u32 n64, u32 v)
{
    u32 phys = n64 & 0x1FFFFFFFu;

    for (u32 i = 0; i < cur->nw; i++)
        if ((cur->w[3 * i] & ~3u) == (phys & ~3u))
            return 0;
    poke_word(g_prer, g_pres, phys, v);
    dc_native_patch(&phys, &v, 1);
    return 1;
}

static int run_case_f(const DCase *c);
static int run_case(const DCase *c0)
{
    if (!g_ninl || g_perturb_run) return run_case_f(c0);
    DCase cl = *c0; DChild *kk = malloc((c0->nk + 1) * sizeof *kk); cl.nk = 0;
    u32 *orig = malloc((c0->nk + 1) * sizeof *orig);
    for (u32 i = 0; i < c0->nk; i++) if (!is_inl(c0->kid[i].addr)) { orig[cl.nk] = i; kk[cl.nk++] = c0->kid[i]; }
    cl.kid = kk;
    g_orig = orig; g_rec_kid = c0->kid; g_rec_nk = c0->nk;
    int r = run_case_f(&cl);
    g_orig = NULL; g_rec_kid = NULL; g_rec_nk = 0;
    free(kk); free(orig);
    return r;
}

static int cmp_u64(const void *a, const void *b) { u64 x = *(const u64 *)a, y = *(const u64 *)b; return x < y ? -1 : x > y; }
static int cmp_u32(const void *a, const void *b) { u32 x = *(const u32 *)a, y = *(const u32 *)b; return x < y ? -1 : x > y; }

/* ---- The session words of the importer's extent authorities (native_ser.c array_extent). A record array's length comes from the count member the game
 * keeps and the pointer to its first record (heap_types.spec `arraycount`), or from the block header of the heap block that holds it. A recorded call
 * holds only the words the original read, and code that walks a pool by its links never reads the pool's base, count or block header. The other
 * recorded calls of the same session read them: the word's value in the epoch that holds the call (sess_value: the call order of the session's cases
 * that hold the word, logged with the epoch and its cases); a change at no known time is a gap (logged), and a word the case holds is its own. The session of a case is the directory of its file; a perturbed variant (cases/perturbed/) is its seed's, the recorded case
 * whose words it repeats (case_session). nat_ser_extent_words names the words of the rows; the next passes add the block header words (magic, next,
 * size) in front of every pointer they hold and of the blocks the headers chain to. */
typedef struct { u32 a, seq, in, out; } SessObs;
typedef struct { char dir[1024]; SessObs *o; u32 n, cap; } Session;
static Session *g_sess;
static int g_nsess;
/* native_ser.c's (a state module without the serializer: no rows, no log) */
__attribute__((weak)) u32 nat_ser_extent_words(u32 *out, u32 max) { (void)out; (void)max; return 0; }
__attribute__((weak)) void nat_ser_extent_note(const char *auth, u32 n64, u32 val, const char *detail) { (void)auth; (void)n64; (void)val; (void)detail; }
static void dc_extent_note(const char *auth, u32 n64, u32 val, const char *detail) { nat_ser_extent_note(auth, n64, val, detail); }

static int sess_of_dir(const char *file)
{
    char d[1024];
    const char *sl = strrchr(file, '/');
    size_t n = sl ? (size_t)(sl - file) : 0;
    if (n >= sizeof d) n = sizeof d - 1;
    memcpy(d, file, n); d[n] = 0;
    for (int i = 0; i < g_nsess; i++) if (!strcmp(g_sess[i].dir, d)) return i;
    g_sess = realloc(g_sess, (size_t)(g_nsess + 1) * sizeof *g_sess);
    memset(&g_sess[g_nsess], 0, sizeof *g_sess);
    strcpy(g_sess[g_nsess].dir, d);
    return g_nsess++;
}
static int in_perturbed_dir(const char *file)
{
    const char *sl = strrchr(file, '/');
    return sl && sl - file >= 10 && !strncmp(sl - 10, "/perturbed", 10);
}
/* the words of a case as sorted (address, entry value) pairs */
static u64 *case_entry_pairs(const DCase *c)
{
    u64 *p = malloc(((size_t)c->nw + 1) * sizeof *p);
    for (u32 k = 0; k < c->nw; k++) p[k] = (u64)c->w[3 * k] << 32 | c->w[3 * k + 1];
    qsort(p, c->nw, sizeof *p, cmp_u64);
    return p;
}
/* The session of a case, and its call sequence number there (*seq). A perturbed variant's are its seed's: the recorded call of the same function whose
 * entry words it shares most (the variant changes one argument or entry word of the seed; the reference's record of it lists the words the reference
 * read or wrote, in its own order, and keeps no sequence number). The seed must share at least half of its words with the variant. */
static int case_session(const DCase *c, u32 *seq)
{
    u64 *cv;
    int best = -1;
    u32 best_n = 0;

    *seq = c->seq;
    if (!in_perturbed_dir(c->file)) return sess_of_dir(c->file);
    cv = case_entry_pairs(c);
    for (int i = 0; i < g_ncases; i++) {
        const DCase *s = &g_cases[i];
        u64 *sv;
        u32 n = 0, x = 0, y = 0;
        if (in_perturbed_dir(s->file) || s->addr != c->addr || s->nw == 0) continue;
        sv = case_entry_pairs(s);
        while (x < s->nw && y < c->nw) {
            if (sv[x] == cv[y]) { n++; x++; y++; }
            else if (sv[x] < cv[y]) x++;
            else y++;
        }
        free(sv);
        if (2 * n >= s->nw && n > best_n) { best_n = n; best = i; }
    }
    free(cv);
    if (best < 0) return -1;
    *seq = g_cases[best].seq;
    return sess_of_dir(g_cases[best].file);
}
static int cmp_obs(const void *a, const void *b)
{
    const SessObs *x = a, *y = b;
    return x->a != y->a ? (x->a < y->a ? -1 : 1) : x->seq != y->seq ? (x->seq < y->seq ? -1 : 1) : 0;
}
static int sess_has(const Session *s, u32 n, u32 a)        /* among its first n (sorted) observations */
{
    u32 lo = 0, hi = n;
    while (lo < hi) { u32 mid = (lo + hi) / 2; if (s->o[mid].a < a) lo = mid + 1; else hi = mid; }
    return lo < n && s->o[lo].a == a;
}
/* the entry and exit values the case files of the session's directory hold for the words of `want` (sorted physical addresses) the session has none of yet */
static u32 sess_scan(Session *s, const u32 *want, u32 nwant)
{
    DIR *d = opendir(s->dir);
    struct dirent *e;
    u32 n0 = s->n;
    if (!d || nwant == 0) { if (d) closedir(d); return 0; }
    while ((e = readdir(d)) != NULL) {
        size_t ln = strlen(e->d_name);
        char path[1300];
        if (ln < 4 || strcmp(e->d_name + ln - 4, ".dcc")) continue;
        snprintf(path, sizeof path, "%s/%s", s->dir, e->d_name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        u8 *b = malloc((size_t)sz + 1);
        if (fread(b, 1, (size_t)sz, f) != (size_t)sz) sz = 0;
        fclose(f);
        long p = 0;
#define SESS_U32(o) (p + (long)(o) + 4 <= sz ? *(const u32 *)(b + p + (o)) : 0u)
        while (p + 20 <= sz) {
            u32 magic = SESS_U32(0), seq = SESS_U32(8), nargs = SESS_U32(16), sl, nw, nk;
            if (magic != 0x31434344u && magic != 0x32434344u) break;
            p += 20;
            sl = SESS_U32(4);
            p += 8 + ((sl + 3) & ~3u) + (long)nargs * 12 + 20;
            nw = SESS_U32(0); p += 4;
            if (p + (long)nw * 12 > sz) break;
            for (u32 i = 0; i < nw; i++) {
                const u32 *w = (const u32 *)(b + p + 12 * i);
                if (!bsearch(&w[0], want, nwant, 4, cmp_u32) || (n0 && sess_has(s, n0, w[0]))) continue;
                if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 256; s->o = realloc(s->o, s->cap * sizeof *s->o); }
                s->o[s->n].a = w[0]; s->o[s->n].seq = seq; s->o[s->n].in = w[1]; s->o[s->n].out = w[2]; s->n++;
            }
            p += (long)nw * 12;
            nk = SESS_U32(0); p += 4;
            for (u32 k = 0; k < nk && p < sz; k++) {
                u32 na = SESS_U32(4), nchg, nin;
                p += 8 + (long)na * 12 + 20;
                nchg = SESS_U32(0); p += 4 + (long)nchg * 8;
                nin = SESS_U32(0); p += 4 + (long)nin * 8;
            }
            if (magic == 0x32434344u) {
                u32 nev = SESS_U32(0); p += 4;
                for (u32 k = 0; k < nev && p < sz; k++) { u32 n = SESS_U32(12); p += 16 + (long)n * 8; }
            }
        }
#undef SESS_U32
        free(b);
    }
    closedir(d);
    qsort(s->o, s->n, sizeof *s->o, cmp_obs);
    return s->n - n0;
}
/* The value of the session's word at physical address a when call `seq` began, from the word's epoch that holds the call. The observations (entry and
 * exit values of the cases that hold the word, in call order) change the word where a case's entry differs from the exit before it, or a case writes
 * it; an epoch runs from one change to the next. The value is the exit of the nearest case before the call when the nearest case after it (if any)
 * enters with the same value; a change between the two is at no known time (a gap). A call before every case that holds the word gets no value.
 * *from / *n: the call that began the epoch and the cases in it. Returns 1 (a value), 0 (none), -1 (a change at no known time). */
static int sess_value(const Session *s, u32 a, u32 seq, u32 *val, u32 *from, u32 *n)
{
    u32 lo = 0, hi = s->n, j = ~0u, k = ~0u, e0, e1;
    while (lo < hi) { u32 mid = (lo + hi) / 2; if (s->o[mid].a < a) lo = mid + 1; else hi = mid; }
    for (u32 i = lo; i < s->n && s->o[i].a == a; i++) {
        if (s->o[i].seq < seq) j = i;
        else if (s->o[i].seq > seq && k == ~0u) k = i;
    }
    if (j == ~0u) return 0;
    if (k != ~0u && s->o[k].in != s->o[j].out) return -1;
    e0 = j;
    while (e0 > lo && s->o[e0].in == s->o[e0].out && s->o[e0 - 1].out == s->o[e0].in) e0--;     /* back to the case that changed it (or the first) */
    e1 = j;
    while (e1 + 1 < s->n && s->o[e1 + 1].a == a && s->o[e1 + 1].in == s->o[j].out && s->o[e1 + 1].out == s->o[j].out) e1++;
    *val = s->o[j].out;
    *from = s->o[e0].seq;
    *n = e1 - e0 + 1;
    return 1;
}
/* the session of every case, and the session words of the extent authorities */
static void sessions_prepare(void)
{
    u32 rows[1024], nrows;
    if (getenv("DC_NO_SESSION_WORDS")) return;
    nrows = nat_ser_extent_words(rows, 1024);
    if (nrows == 0) return;
    for (u32 i = 0; i < nrows; i++) rows[i] &= 0x1FFFFFFCu;
    qsort(rows, nrows, 4, cmp_u32);
    for (int i = 0; i < g_ncases; i++) g_cases[i].sess = case_session(&g_cases[i], &g_cases[i].sess_seq) + 1;
    for (int si = 0; si < g_nsess; si++) {
        Session *s = &g_sess[si];
        u32 *nxt = NULL, nn = 0, done = 0;
        if (in_perturbed_dir(s->dir) || !strcmp(s->dir + (strlen(s->dir) >= 10 ? strlen(s->dir) - 10 : 0), "/perturbed")) continue;
        sess_scan(s, rows, nrows);
        /* the block headers: in front of every pointer a row word holds (magic, next and size of the payload's header), then along the heap's chain, the
         * header each found next word names (the next block: the pools a boot allocation made one after another), a few blocks on */
        for (int pass = 0; pass < 4; pass++) {
            u32 nh = 0;
            u32 *hdr = malloc(((size_t)(s->n - done) * 3 + 1) * 4);
            for (u32 i = done; i < s->n; i++) {
                u32 v = s->o[i].in, b = v & 0x1FFFFFFFu;
                if ((v & 0xE0000003u) != 0x80000000u || b < 32u || b + 32u >= GC_RDRAM_SIZE || (i > done && s->o[i - 1].a == s->o[i].a && s->o[i - 1].in == v)) continue;
                if (bsearch(&s->o[i].a, rows, nrows, 4, cmp_u32)) {        /* a row's pointer: its payload's header */
                    hdr[nh++] = b - 32u; hdr[nh++] = b - 28u; hdr[nh++] = b - 20u;
                    nxt = realloc(nxt, (nn + 1) * 4); nxt[nn++] = b - 28u;
                } else {
                    int is_next = 0;
                    for (u32 j = 0; j < nn && !is_next; j++) is_next = nxt[j] == s->o[i].a;
                    if (is_next && b > s->o[i].a) {                            /* a header's next word: the next header */
                        hdr[nh++] = b; hdr[nh++] = b + 4u; hdr[nh++] = b + 12u;
                        nxt = realloc(nxt, (nn + 1) * 4); nxt[nn++] = b + 4u;
                    }
                }
            }
            done = s->n;
            qsort(hdr, nh, 4, cmp_u32);
            u32 fresh = sess_scan(s, hdr, nh);
            free(hdr);
            if (!fresh) break;
            done = 0;           /* (the sort moved the new words among the old: the next pass looks at all of them, the old ones add nothing new) */
        }
        free(nxt);
        if (getenv("DC_SESSION_SHOW"))      /* DC_SESSION_SHOW=1: the session words found (debugging an extent gap) */
            for (u32 i = 0; i < s->n; i++) fprintf(stderr, "session %s: %08X seq %u = %08X -> %08X\n", s->dir, 0x80000000u | s->o[i].a, s->o[i].seq, s->o[i].in, s->o[i].out);
    }
    if (getenv("DC_SESSION_SHOW")) fprintf(stderr, "session words: %u row words, %d sessions\n", nrows, g_nsess);
}
/* the importer's question (native_ser.c extent_bytes): the value of the word at n64 that the case does not hold, as its session holds it */
int dc_extent_word(u32 n64, u32 *val)
{
    u32 a = n64 & 0x1FFFFFFCu;
    if (!cur || cur->sess <= 0 || cur->sess > g_nsess) return 0;
    for (u32 i = 0; i < cur->nw; i++) if (cur->w[3 * i] == a) return 0;      /* the case holds it: its own value is the image's */
    const Session *s = &g_sess[cur->sess - 1];
    u32 from = 0, n = 0;
    char d[1300];
    int r = sess_value(s, a, cur->sess_seq, val, &from, &n);
    if (r < 0) {             /* the word changed between the cases on either side of the call: a gap, no value */
        snprintf(d, sizeof d, "%s: call %u lies between two epochs", s->dir, cur->sess_seq);
        dc_extent_note("session-gap", 0x80000000u | a, 0, d);
    }
    if (r <= 0) return 0;
    snprintf(d, sizeof d, "%s: epoch from call %u, %u cases", s->dir, from, n);
    dc_extent_note("session-word", 0x80000000u | a, *val, d);
    return 1;
}

/* The words the callees of the call read (the `in` lists of the recorded calls) that the case does not hold: a perturbed variant's record lists the words the
 * reference itself read or wrote, and the reference answered its callees from the recording, so what they read is not among them. The native code runs
 * those callees for real (or reads the words itself where the original handed a string or table to a callee), so the entry image gets the recorded
 * values; a word the case holds is left alone (the variant's own value). They join the touched words with entry = exit: nothing wrote them. */
static DCase *case_with_callee_reads(const DCase *c)
{
    DCase *m = malloc(sizeof *m);
    u32 *ph = malloc(((size_t)c->nw + 1) * 4), extra = 0, cap = c->nw;

    *m = *c;
    for (u32 i = 0; i < c->nw; i++) ph[i] = c->w[3 * i];
    qsort(ph, c->nw, 4, cmp_u32);
    m->w = malloc(((size_t)cap + 1) * 12);
    memcpy(m->w, c->w, (size_t)c->nw * 12);
    for (u32 k = 0; k < c->nk; k++) {
        const DChild *d = &c->kid[k];

        for (u32 i = 0; i < d->nin; i++) {
            u32 p = d->in[2 * i], v = d->in[2 * i + 1];

            if (p >= GC_RDRAM_SIZE || bsearch(&p, ph, c->nw, 4, cmp_u32)) continue;
            for (u32 j = 0; j < extra; j++) if (m->w[3 * (c->nw + j)] == p) goto have;
            if (c->nw + extra == cap) { cap = cap * 2 + 16; m->w = realloc(m->w, ((size_t)cap + 1) * 12); }
            m->w[3 * (c->nw + extra)] = p; m->w[3 * (c->nw + extra) + 1] = v; m->w[3 * (c->nw + extra) + 2] = v; extra++;
          have:;
        }
    }
    m->nw = c->nw + extra;
    free(ph);
    return m;
}

static u32 *g_fill_a, *g_fill_v; static u32 g_nfill;     /* --fill: the ROM constants of the image (parse_fill) */
/* --fill-overlay FILE (repeatable; `ADDR VALUE` lines, hex, in address order): the .data / .rodata words of one code overlay that no function writes
 * (tools/native/dc.py overlay_constants). The front end's overlay and the battle HUD's load at the same address (0x8038A400) and one's data lies over
 * the other's code or .bss, so a case gets an overlay's words only when it shows that overlay loaded: it holds at least one nonzero word of the
 * overlay with the overlay's value and none with another value (ovl_loaded). */
#define DC_NOVL 4
static struct { u32 *a, *v, n; } g_ovl[DC_NOVL];
static u32 g_novl;
static int ovl_find(u32 k, u32 phys, u32 *val)
{
    u32 lo = 0, hi = g_ovl[k].n;
    while (lo < hi) { u32 m = (lo + hi) / 2; if (g_ovl[k].a[m] < phys) lo = m + 1; else hi = m; }
    if (lo >= g_ovl[k].n || g_ovl[k].a[lo] != phys) return 0;
    if (val) *val = g_ovl[k].v[lo];
    return 1;
}
/* the overlays case c shows loaded, a bit per --fill-overlay file */
static u32 ovl_loaded(const DCase *c)
{
    u32 mask = 0;
    for (u32 k = 0; k < g_novl; k++) {
        u32 same = 0, other = 0, v;
        for (u32 i = 0; i < c->nw; i++)
            if (ovl_find(k, c->w[3 * i] & ~3u, &v)) {
                if (c->w[3 * i + 1] != v) other++;
                else if (v) same++;
            }
        if (same && !other) mask |= 1u << k;
    }
    return mask;
}
static int run_case_f(const DCase *c)
{
    if (!g_perturb_run && !getenv("DC_NO_CALLEE_READS")) c = case_with_callee_reads(c);
    cur = c; next_kid = 0; g_callee_depth = 0; g_real_depth = 0; g_real_top = 0; g_ref_direct_depth = 0; nwhy = 0; why[0] = 0; failed = 0;
    ev_reset(c);
    memset(g_staged, 0, sizeof g_staged); nat_stage_hook = stage_mark;
    memset(gc_rdram, 0, GC_RDRAM_SIZE); memset(pp_scratch, 0, PP_SCRATCH_SIZE);
    if (g_perturb_run) for (u32 i = 0; i < g_nfill; i++) poke_word(gc_rdram, pp_scratch, g_fill_a[i], g_fill_v[i]);     /* the ROM constants (--fill) */
    if (g_perturb_run) {                                    /* the constants of the overlay the case shows loaded (--fill-overlay) */
        u32 loaded = ovl_loaded(c);
        for (u32 k = 0; k < g_novl; k++)
            if (loaded & (1u << k)) for (u32 i = 0; i < g_ovl[k].n; i++) poke_word(gc_rdram, pp_scratch, g_ovl[k].a[i], g_ovl[k].v[i]);
    }
    for (u32 i = 0; i < c->nw; i++) poke_word(gc_rdram, pp_scratch, c->w[3 * i], c->w[3 * i + 1]);
    /* The stack arguments (the fifth on): the ROM's caller stores them in its outgoing argument area at sp + 0x10 before the call, and a callee
     * without a frame of its own may spill its argument registers there again (ai_path_nearest writes a_cur to sp + 0x10). The reference port takes
     * them from the argument list, so where its port spills, the recording shows the slot change from whatever it held to the argument: on the
     * ROM the caller had stored that value, and the spill changes nothing. Such a slot (recorded exit = the argument, entry another value) enters
     * holding the argument, as the ROM's caller left it. */
    for (u32 i = 4; i < c->nargs && i < PP_MAXARGS; i++) {
        u32 slot = (c->entry_sp + 0x10u + 4u * (i - 4u)) & 0x1FFFFFFFu;
        if (c->a[i].k != 'i') continue;
        for (u32 k = 0; k < c->nw; k++)
            if (c->w[3 * k] == slot && c->w[3 * k + 2] == (u32)c->a[i].bits && c->w[3 * k + 1] != c->w[3 * k + 2])
                poke_word(gc_rdram, pp_scratch, slot, (u32)c->a[i].bits);
    }
    dc_native_complete(gc_rdram, pp_scratch, c->w, c->nw);
    memcpy(g_prer, gc_rdram, GC_RDRAM_SIZE); memcpy(g_pres, pp_scratch, PP_SCRATCH_SIZE);
    dc_native_import(gc_rdram, pp_scratch);
    if (!dc_native_identity) {
        /* the serializer alone must reproduce the image: a difference here is the module's, not the function's */
        u8 *tr = malloc(GC_RDRAM_SIZE), *ts = malloc(PP_SCRATCH_SIZE);
        memcpy(tr, g_prer, GC_RDRAM_SIZE); memcpy(ts, g_pres, PP_SCRATCH_SIZE);
        dc_native_export(tr, ts);
        for (u32 i = 0; i < c->nw; i++) {
            u32 p = c->w[3 * i];
            if (p >= GC_RDRAM_SIZE && 0x80000000u + p < c->entry_sp) continue;
            if (peek_word(tr, ts, p) != peek_word(g_prer, g_pres, p)) { fail("SERIALIZER round trip changes 0x%08X (%08X -> %08X)", 0x80000000u | p, peek_word(g_prer, g_pres, p), peek_word(tr, ts, p)); break; }
        }
        free(tr); free(ts);
        if (failed) return 1;
    }
    dc_native_prepare(c->w, c->nw, g_objects);
    pp_sp_set_n64(c->entry_sp);
    PPArg a[PP_MAXARGS];
    memset(a, 0, sizeof a);
    for (int i = 0; i < PP_MAXARGS; i++) a[i].k = 'i';
    for (u32 i = 0; i < c->nargs; i++) {
        a[i].k = (char)c->a[i].k;
        switch (a[i].k) {
        case 'f': { u32 t = (u32)c->a[i].bits; memcpy(&a[i].v.f, &t, 4); } break;
        case 'd': memcpy(&a[i].v.d, &c->a[i].bits, 8); break;
        case 'l': a[i].v.l = c->a[i].bits; break;
        default: a[i].v.i = (u32)c->a[i].bits;
        }
    }
    jmp_buf jb;
    pp_fault_jmp = &jb;
    PPRet r; memset(&r, 0, sizeof r);
    if (setjmp(jb)) {
        g_in_call = 0;
        pp_fault_jmp = NULL; pp_port_reset();
        if (g_real_top) fail("fault: %s, inside the callee 0x%08X (running for real)", pp_fault_msg, g_real_top);
        else fail("fault: %s", pp_fault_msg);
        return 1;
    }
    pp_call_nargs = (int)c->nargs;
    volatile int parked = 0;
    jmp_buf pk;
    if (g_park) { g_park_jb = &pk; if (setjmp(pk)) parked = 1; }
    g_in_call = !parked;
    if (!parked) r = pp_run_port(g_info, a);
    else { pp_cr_park_finish(); pp_port_reset(); pp_sp_set_n64(c->entry_sp); memset(&r, 0, sizeof r); }
    g_in_call = 0;
    g_park_jb = NULL;
    pp_fault_jmp = NULL;
    dc_native_export(gc_rdram, pp_scratch);
    if (!dc_native_identity) dc_native_export_final(gc_rdram, pp_scratch);

    skip_direct(0);
    if (g_perturb_run) {          /* the reference's own result is what gets recorded; only the callee log must have held (not with real callees: the reference's calls are the log) */
        if (next_kid != c->nk && !g_ref_real) fail("made %u of %u recorded calls", next_kid, c->nk);
        /* a variant whose run passes by a switch event of its seed is no case: the native replay applies every event or fails */
        for (u32 e = 0; e < c->nev; e++) if (!g_ev_done[e]) { fail("switch event %u (call %u, switch point %u, 0x%08X) not reached", e, c->ev[e].child, c->ev[e].ordinal, c->ev[e].sw); break; }
        return failed;
    }
    /* return value */
    char rk = (char)(c->retk & 0xFF);
    if (rk == 'i' || rk == 'l') {
        u32 mask = (rk == 'i' && g_info->rbits > 0 && g_info->rbits < 32) ? (1u << g_info->rbits) - 1u : 0xFFFFFFFFu;
        if ((r.i & mask) != (c->ri & mask)) fail("return 0x%08X, recorded 0x%08X", r.i, c->ri);
        if (rk == 'l' && r.i2 != c->ri2) fail("return low word 0x%08X, recorded 0x%08X", r.i2, c->ri2);
    } else if (rk == 'f') {
        u32 t; memcpy(&t, &r.f, 4);
        if (t != c->rf) fail("return float bits 0x%08X, recorded 0x%08X", t, c->rf);
    } else if (rk == 'd') {
        u64 t; memcpy(&t, &r.d, 8);
        if (t != c->rd) fail("return double bits 0x%016llX, recorded 0x%016llX", (unsigned long long)t, (unsigned long long)c->rd);
    }
    if (next_kid != c->nk) fail("made %u of %u recorded calls", next_kid, c->nk);
    for (u32 e = 0; e < c->nev; e++) if (!g_ev_done[e]) { fail("switch event %u (call %u, switch point %u, 0x%08X) not reached", e, c->ev[e].child, c->ev[e].ordinal, c->ev[e].sw); break; }
    /* touched words at their exit values */
    int shown = 0;
    for (u32 i = 0; i < c->nw; i++) {
        u32 p = c->w[3 * i], want = c->w[3 * i + 2], got = peek_word(gc_rdram, pp_scratch, p);
        if (p >= GC_RDRAM_SIZE && 0x80000000u + p < c->entry_sp) continue;   /* the call's own frame and its callees' frames: recorded as input only */
        if (p >= GC_RDRAM_SIZE && 0x80000000u + p >= c->entry_sp && 0x80000000u + p < c->entry_sp + 16u) continue;   /* the o32 home slots of a0..a3: the callee's own spill area (the original may save its register arguments there; native code has no registers) */
        if (reloc_place(p) != p) {            /* a word the reference keeps where the ROM does not (--relocate): the ROM's place holds it, this one keeps its entry */
            u32 at = reloc_place(p), there = peek_word(gc_rdram, pp_scratch, at), entry = c->w[3 * i + 1];
            if (there != reloc_value(p, want) && shown++ < (getenv("DC_SHOW") ? atoi(getenv("DC_SHOW")) : 6))
                fail("word 0x%08X = %08X, recorded %08X at the reference's 0x%08X (reference_bugs.tsv)", 0x80000000u | at, there, reloc_value(p, want), 0x80000000u | p);
            if (got != entry && shown++ < (getenv("DC_SHOW") ? atoi(getenv("DC_SHOW")) : 6))
                fail("word 0x%08X = %08X, entry %08X (the ROM keeps the reference's place of a moved record as it was: reference_bugs.tsv)", 0x80000000u | p, got, entry);
            continue;
        }
        want = reloc_value(p, want);
        if (got != want && shown++ < (getenv("DC_SHOW") ? atoi(getenv("DC_SHOW")) : 6)) fail("word 0x%08X = %08X, recorded %08X (entry %08X)", 0x80000000u | p, got, want, c->w[3 * i + 1]);   /* DC_SHOW=N: the first N differing words */
    }
    /* words outside the recorded set must be as they were (the ROM's place of a moved recorded word was compared above) */
    u8 *mark = calloc((GC_RDRAM_SIZE + PP_SCRATCH_SIZE) >> 5, 1);
    for (u32 i = 0; i < c->nw; i++) {
        u32 at = reloc_place(c->w[3 * i]);
        mark[c->w[3 * i] >> 5] |= (u8)(1u << ((c->w[3 * i] >> 2) & 7));
        mark[at >> 5] |= (u8)(1u << ((at >> 2) & 7));
    }
    int stray = 0;
    for (u32 p = 0; p < GC_RDRAM_SIZE + PP_SCRATCH_SIZE; p += 4) {
        if (mark[p >> 5] & (1u << ((p >> 2) & 7))) continue;
        if (p >= GC_RDRAM_SIZE && 0x80000000u + p < c->entry_sp + 16u) continue;      /* the function's own emulated frame and the o32 home slots of a0..a3 */
        u32 was = peek_word(g_prer, g_pres, p), now = peek_word(gc_rdram, pp_scratch, p);
        if (was != now && stray++ < (getenv("DC_SHOW") ? atoi(getenv("DC_SHOW")) : 4)) fail("stray write 0x%08X: %08X -> %08X (the original never touched it)", 0x80000000u | p, was, now);
    }
    free(mark);
    return failed;
}

/* ---- perturbed variants (diffcheck --perturb) ------------------------------------------------------------------------
 * A recorded call is varied (one argument or one touched entry word changed) and the REFERENCE (the unconverted port, a
 * PP_CALLREC build in identity mode) is run on it with the recorded callee log replayed; the recorder inside it writes the
 * variant as a new case. A variant whose callee calls differ from the recording is dropped: what those callees
 * would have done is unknown. */
static u32 lcg(u64 *s) { *s = *s * 6364136223846793005ull + 1442695040888963407ull; return (u32)(*s >> 33); }
static int ptr_like(u32 v) { return v >= 0x80000000u && v < 0x80840000u; }
/* --keep LO-HI[,LO-HI...] (N64 addresses, hex): words the variants never change. A converted function has its code constants
 * (the ROM's .rodata words the original reads from memory) compiled in; a variant that changes such a word is a different
 * program, not a different input. The converted file lists them in a `dc-keep:` line of its header. */
#define DC_NKEEP 32
static u32 g_keep_lo[DC_NKEEP], g_keep_hi[DC_NKEEP]; static int g_nkeep;
/* --relocate REF_LO:REF_HI:ROM_LO[,...] and --relocate-ptrs ADDR[,...] (hex, tools/native/reference_bugs.tsv via dc.py): a record the reference (which recorded
 * the cases) puts at [REF_LO, REF_HI) and the ROM at ROM_LO. The recorded words of the range are compared at the ROM's place, the range itself must keep its
 * entry words (the ROM never writes there), and a word of --relocate-ptrs whose recorded value lies in a range holds the ROM's address of it */
#define DC_NRELOC 8
#define DC_NRELOC_PTRS 16
static u32 g_reloc_lo[DC_NRELOC], g_reloc_hi[DC_NRELOC], g_reloc_rom[DC_NRELOC], g_reloc_ptr[DC_NRELOC_PTRS];
static int g_nreloc, g_nreloc_ptrs;
static void parse_relocate(const char *s)
{
    while (*s && g_nreloc < DC_NRELOC) {
        char *e;
        g_reloc_lo[g_nreloc] = (u32)strtoul(s, &e, 16) & 0x1FFFFFFFu;
        if (*e != ':') break;
        g_reloc_hi[g_nreloc] = (u32)strtoul(e + 1, &e, 16) & 0x1FFFFFFFu;
        if (*e != ':') break;
        g_reloc_rom[g_nreloc++] = (u32)strtoul(e + 1, &e, 16) & 0x1FFFFFFFu;
        s = (*e == ',') ? e + 1 : e;
    }
}
static void parse_relocate_ptrs(const char *s)
{
    while (*s && g_nreloc_ptrs < DC_NRELOC_PTRS) {
        char *e;
        g_reloc_ptr[g_nreloc_ptrs++] = (u32)strtoul(s, &e, 16) & 0x1FFFFFFFu;
        if (e == s) break;
        s = (*e == ',') ? e + 1 : e;
    }
}
/* the ROM's place of reference word p (physical), or p itself when no range moves it */
static u32 reloc_place(u32 p)
{
    for (int k = 0; k < g_nreloc; k++) if (p >= g_reloc_lo[k] && p < g_reloc_hi[k]) return p - g_reloc_lo[k] + g_reloc_rom[k];
    return p;
}
/* the recorded value of word p as the ROM has it: a pointer word's address inside a moved range is the ROM's */
static u32 reloc_value(u32 p, u32 v)
{
    for (int i = 0; i < g_nreloc_ptrs; i++)
        if (g_reloc_ptr[i] == p) { u32 q = reloc_place(v & 0x1FFFFFFFu); return q != (v & 0x1FFFFFFFu) ? (v & 0xE0000000u) | q : v; }
    return v;
}
static void parse_keep(const char *s)
{
    while (*s && g_nkeep < DC_NKEEP) {
        char *e; u32 lo = (u32)strtoul(s, &e, 16); u32 hi = lo;
        if (*e == '-') hi = (u32)strtoul(e + 1, &e, 16);
        g_keep_lo[g_nkeep] = lo; g_keep_hi[g_nkeep] = hi; g_nkeep++;
        s = (*e == ',') ? e + 1 : e;
        if (e == s && *s) break;
    }
}
/* --const ADDR=VAL[,ADDR=VAL...] (hex words): the ROM constants a converted function has compiled in. The recorded case holds the words
 * the original read; a variant can make it read one the recording never read, which the replayed image holds as 0. Every case
 * gets these words (entry = exit = VAL) unless it has them, and the variants leave them alone. */
#define DC_NCONST 160
static u32 g_const_a[DC_NCONST], g_const_v[DC_NCONST]; static int g_nconst;
static void parse_const(const char *s)
{
    while (*s && g_nconst < DC_NCONST) {
        char *e; u32 a = (u32)strtoul(s, &e, 16);
        if (*e != '=') break;
        u32 v = (u32)strtoul(e + 1, &e, 16);
        g_const_a[g_nconst] = a; g_const_v[g_nconst] = v; g_nconst++;
        s = (*e == ',') ? e + 1 : e;
        if (*e != ',') break;
    }
}
/* --fill FILE (lines `ADDR VALUE`, hex): the ROM constants of the image, the words of the shipped .data / .rodata segments that no function writes
 * (tools/native/dc.py rom_constants), modelled or not: the native code has them compiled in or its model starts out holding them. A recording holds only the words the
 * seed read; a variant can take a path that reads one the seed never read, which the replayed image held as 0 while the native code uses the constant.
 * The perturbation runs (seed capture and variants) start from an image holding them, and the variants leave them alone (as `dc-keep:` words). */
static void parse_fill(const char *path)
{
    FILE *f = fopen(path, "r");
    unsigned a, v; u32 cap = 0;
    if (!f) { fprintf(stderr, "dc: --fill %s: cannot open\n", path); exit(2); }
    while (fscanf(f, "%x %x", &a, &v) == 2) {
        if (g_nfill == cap) { cap = cap ? 2 * cap : 4096; g_fill_a = realloc(g_fill_a, cap * 4); g_fill_v = realloc(g_fill_v, cap * 4); }
        g_fill_a[g_nfill] = a & 0x1FFFFFFFu; g_fill_v[g_nfill] = v; g_nfill++;     /* the file is in address order */
    }
    fclose(f);
}
static int filled(u32 phys)
{
    u32 lo = 0, hi = g_nfill;
    while (lo < hi) { u32 m = (lo + hi) / 2; if (g_fill_a[m] < phys) lo = m + 1; else hi = m; }
    return lo < g_nfill && g_fill_a[lo] == (phys & ~3u);
}
/* --fill-overlay FILE: the words of one overlay (g_ovl) */
static void parse_fill_overlay(const char *path)
{
    FILE *f = fopen(path, "r");
    unsigned a, v; u32 cap = 0;
    if (!f) { fprintf(stderr, "dc: --fill-overlay %s: cannot open\n", path); exit(2); }
    if (g_novl == DC_NOVL) { fprintf(stderr, "dc: more than %d --fill-overlay files\n", DC_NOVL); exit(2); }
    while (fscanf(f, "%x %x", &a, &v) == 2) {
        if (g_ovl[g_novl].n == cap) { cap = cap ? 2 * cap : 1024; g_ovl[g_novl].a = realloc(g_ovl[g_novl].a, cap * 4); g_ovl[g_novl].v = realloc(g_ovl[g_novl].v, cap * 4); }
        g_ovl[g_novl].a[g_ovl[g_novl].n] = a & 0x1FFFFFFFu; g_ovl[g_novl].v[g_ovl[g_novl].n] = v; g_ovl[g_novl].n++;
    }
    fclose(f);
    g_novl++;
}
/* a word the variants leave alone: a ROM constant (--fill, the words of an overlay the seed shows loaded: `loaded`, ovl_loaded), a dc-keep or dc-const word */
static int kept(u32 phys, u32 loaded)
{
    u32 a = 0x80000000u | phys;
    if (filled(phys)) return 1;
    for (u32 k = 0; k < g_novl; k++) if ((loaded & (1u << k)) && ovl_find(k, phys & ~3u, NULL)) return 1;
    for (int i = 0; i < g_nkeep; i++) if (a >= g_keep_lo[i] && a <= g_keep_hi[i]) return 1;
    for (int i = 0; i < g_nconst; i++) if (a == g_const_a[i]) return 1;
    return 0;
}
static u32 vary(u32 x, u64 *s)
{
    switch (lcg(s) % 12) {
    case 0: return x + 1;
    case 1: return x - 1;
    case 2: return 0;
    case 3: return ~x;
    case 4: return x ^ (1u << (lcg(s) % 32));
    case 5: return x ^ 0x80000000u;
    case 6: return x * 2;
    case 7: { u32 sh = 8 * (lcg(s) % 4); u32 b = (x >> sh) & 0xFF; b = (lcg(s) & 1) ? b + 1 : b - 1; return (x & ~(0xFFu << sh)) | ((b & 0xFF) << sh); }
    case 8: return x + 2 + lcg(s) % 3;
    case 9: return 0xFFFFFFFFu;
    case 10: { u32 sh = 16 * (lcg(s) & 1); u32 h = (x >> sh) & 0xFFFF; h = (lcg(s) & 1) ? h + 1 : h - 1; return (x & ~(0xFFFFu << sh)) | ((h & 0xFFFF) << sh); }
    default: return lcg(s) % 17;
    }
}
/* --vary A=V[,A=V...][;A=V...] (N64 addresses and words, hex): forced variants. Every group makes, for each recorded case whose touched
 * words include all its addresses, one variant with those entry words set: the boundary a pair of words has to hit exactly (a float
 * difference equal to its limit, a counter at its edge) that +-1 and random changes never reach. The reference runs the variant, as
 * for any perturbed case. The converted file lists the groups in `dc-vary:` lines of its header. */
#define DC_NVARY 64
static u32 g_vary_a[DC_NVARY], g_vary_v[DC_NVARY]; static int g_vary_g[DC_NVARY]; static int g_nvary, g_nvgroups;
static void parse_vary(const char *s)
{
    while (*s && g_nvary < DC_NVARY) {
        char *e; u32 a = (u32)strtoul(s, &e, 16);
        if (*e != '=') break;
        u32 v = (u32)strtoul(e + 1, &e, 16);
        g_vary_a[g_nvary] = a; g_vary_v[g_nvary] = v; g_vary_g[g_nvary] = g_nvgroups; g_nvary++;
        if (*e == ';') { g_nvgroups++; e++; } else if (*e == ',') e++; else break;
        s = e;
    }
    g_nvgroups++;
}
static int vary_group(const DCase *c, DCase *v, int grp)
{
    int any = 0;
    *v = *c; v->w = malloc((size_t)c->nw * 12 + 4); memcpy(v->w, c->w, (size_t)c->nw * 12);
    for (int i = 0; i < g_nvary; i++) {
        if (g_vary_g[i] != grp) continue;
        u32 ph = g_vary_a[i] & 0x1FFFFFFFu, hit = 0;
        for (u32 j = 0; j < c->nw; j++) if (c->w[3 * j] == ph) { v->w[3 * j + 1] = g_vary_v[i]; hit = 1; break; }
        if (!hit) { free(v->w); return 0; }
        any = 1;
    }
    if (!any) { free(v->w); return 0; }
    return 1;
}
static void add_consts(DCase *c)
{
    for (int i = 0; i < g_nconst; i++) {
        u32 ph = g_const_a[i] & 0x1FFFFFFFu, have = 0;
        for (u32 j = 0; j < c->nw; j++) if (c->w[3 * j] == ph) { have = 1; break; }
        if (have) continue;
        c->w = realloc(c->w, ((size_t)c->nw + 1) * 12 + 4);
        c->w[3 * c->nw] = ph; c->w[3 * c->nw + 1] = g_const_v[i]; c->w[3 * c->nw + 2] = g_const_v[i];
        c->nw++;
    }
}
/* An o32 argument past the fourth is passed in the caller's frame (entry sp + 16 + 4 * (i - 4)): the caller stored it there before the call, so the
 * slot's entry word is the argument. A variant that changes such an argument changes the slot's entry word with it (the reference's entry stores the
 * argument into the slot during the call; a slot left at the seed's value would be a word the call "changed" that no caller leaves different). */
static void stack_arg_sync(DCase *v, u32 i)
{
    if (i < 4 || v->a[i].k == 'd') return;
    u32 slot = (v->entry_sp + 16u + 4u * (i - 4u)) & 0x1FFFFFFFu;
    for (u32 j = 0; j < v->nw; j++) if (v->w[3 * j] == slot) { v->w[3 * j + 1] = (u32)v->a[i].bits; return; }
}

static int perturb(const DCase *c, DCase *v, u64 seed, int n)
{
    *v = *c; v->w = malloc((size_t)c->nw * 12 + 4); memcpy(v->w, c->w, (size_t)c->nw * 12);
    /* DC_PERTURB_EXACT=1: no variation; the case itself is run on the reference and recorded with the reference's result. This is how
     * hand-written seed cases (tools/native/targeted/seed_cases.py: arguments and entry words chosen for a branch the sessions never
     * reach) get their expected exit words and callee log. Only variant 0 exists. */
    if (getenv("DC_PERTURB_EXACT")) return n == 0;
    u32 nargcand = 0, cand[PP_MAXARGS + 1];
    for (u32 i = 0; i < c->nargs; i++) if ((c->a[i].k == 'i' && !ptr_like((u32)c->a[i].bits)) || c->a[i].k == 'f') cand[nargcand++] = i;
    u64 s = seed;
    /* the first variants walk the neighbourhood of every integer argument (+-1, +-2, +-3): the boundaries of the
     * function's own comparisons sit there */
    static const int delta[6] = { 1, -1, 2, -2, 3, -3 };
    if (nargcand && (u32)n < nargcand * 6) {
        u32 i = cand[(u32)n / 6];
        if (v->a[i].k != 'i') return 0;
        v->a[i].bits = (u32)((s32)(u32)v->a[i].bits + delta[n % 6]);
        stack_arg_sync(v, i);
        return 1;
    }
    /* then random variants of one to three changes (an argument or an entry word each) */
    int nch = 1 + (int)(lcg(&s) % 3), changed = 0;
    u32 loaded = ovl_loaded(c);
    for (int ch = 0; ch < nch; ch++) {
        int byarg = nargcand && (c->nw == 0 || lcg(&s) % 3 == 0);
        if (byarg) {
            u32 i = cand[lcg(&s) % nargcand];
            u32 nv = vary((u32)v->a[i].bits, &s);
            if (nv != (u32)v->a[i].bits) { v->a[i].bits = nv; stack_arg_sync(v, i); changed = 1; }
            continue;
        }
        for (u32 tries = 0; c->nw && tries < 16; tries++) {
            u32 j = lcg(&s) % c->nw;
            if (ptr_like(v->w[3 * j + 1]) || kept(v->w[3 * j], loaded)) continue;
            u32 nv = vary(v->w[3 * j + 1], &s);
            if (nv == v->w[3 * j + 1]) continue;
            v->w[3 * j + 1] = nv; changed = 1;
            break;
        }
    }
    return changed;
}

static void on_alarm(int s) { (void)s; const char m[] = "TIMEOUT\n"; (void)!write(3, m, sizeof m - 1); _exit(124); }


/* does the record written by the reference touch a word of the exception vector page the seed case did not? (reads count too) */
static int record_touches_low(const char *rf, const DCase *seed)
{
    FILE *f = fopen(rf, "rb");
    if (!f) return 0;
    u32 hdr[5], retk, sl, nw, i2, fb; u64 d; int low = 0;
    if (fread(hdr, 4, 5, f) == 5 && (hdr[0] == 0x31434344u || hdr[0] == 0x32434344u) && rd32(f, &retk) && rd32(f, &sl) && sl <= 256 && !fseek(f, (long)((sl + 3) & ~3u), SEEK_CUR)) {
        DArg a[PP_MAXARGS];
        if (read_args(f, a, hdr[4]) && read_ret(f, &i2, &i2, &fb, &d) && rd32(f, &nw)) {
            for (u32 i = 0; i < nw; i++) {
                u32 w[3]; if (fread(w, 4, 3, f) != 3) break;
                if (w[0] >= 0x400u) continue;
                int has = 0;
                for (u32 j = 0; j < seed->nw; j++) if (seed->w[3 * j] == w[0]) { has = 1; break; }
                if (!has) low = 1;
            }
        }
    }
    fclose(f);
    return low;
}


/* Appends the record(s) the reference wrote for a variant to `of`, with the words of the variant that the record lacks added (entry = exit).
 * The reference answers every callee from the recording, so the words a callee read are never touched in its run; the native code runs most callees for real and
 * needs them. The variant holds them (they are the seed case's entry words, with the variant's change): a word the reference did not touch keeps its entry value.
 * Returns the number of records written. */
static int append_merged(FILE *of, const char *rf, const DCase *v)
{
    FILE *f = fopen(rf, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    u8 *b = malloc((size_t)n + 8);
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return 0; }
    fclose(f);
    long p = 0; int recs = 0;
    while (p + 28 <= n) {
        u32 hdr[5], sl, nw, nk;
        memcpy(hdr, b + p, 20);
        if (hdr[0] != 0x31434344u && hdr[0] != 0x32434344u) break;
        long q = p + 20 + 4;                                  /* after the header and the return kind */
        memcpy(&sl, b + q, 4); q += 4 + (long)((sl + 3) & ~3u);
        q += (long)hdr[4] * 12 + 20;                           /* arguments (u32 kind, u64 bits), return (3 x u32, u64) */
        if (q + 4 > n) break;
        memcpy(&nw, b + q, 4);
        long wpos = q + 4, wend = wpos + (long)nw * 12;
        if (wend + 4 > n) break;
        long r = wend;
        memcpy(&nk, b + r, 4); r += 4;
        u32 *kid_addr = malloc(((size_t)nk + 1) * 4);         /* the reference's own calls, in its order */
        for (u32 k2 = 0; k2 < nk && r + 8 <= n; k2++) {
            u32 na, nc, ni;
            memcpy(&kid_addr[k2], b + r, 4);
            memcpy(&na, b + r + 4, 4); r += 8 + (long)na * 12 + 20;
            if (r + 4 > n) { r = n + 1; break; }
            memcpy(&nc, b + r, 4); r += 4 + (long)nc * 8;
            if (r + 4 > n) { r = n + 1; break; }
            memcpy(&ni, b + r, 4); r += 4 + (long)ni * 8;
        }
        if (hdr[0] == 0x32434344u && r + 4 <= n) {          /* the switch events: copied with the record */
            u32 nev, ne;
            memcpy(&nev, b + r, 4); r += 4;
            for (u32 e = 0; e < nev && r + 16 <= n; e++) { memcpy(&ne, b + r + 12, 4); r += 16 + (long)ne * 8; }
        }
        if (r > n) { free(kid_addr); break; }
        u32 *have = malloc(((size_t)nw + 1) * 4);
        for (u32 i = 0; i < nw; i++) memcpy(&have[i], b + wpos + (long)i * 12, 4);
        qsort(have, nw, 4, cmp_u32);
        u32 extra = 0;
        /* DC_SEED_TOUCHED=1 (a seed that states a whole session image, tools/native/targeted/image_state.py, run with real callees): the record keeps
         * the words the reference touched only, as a recorded call does. DC_PERTURB_NOMERGE=1 (seeds that are a whole reference image,
         * tools/native/targeted/s2x2b_lib.py, run with every callee real): the record already holds every word the call read, its callees' included;
         * the image's other words are not part of the case. */
        int touched_only = getenv("DC_SEED_TOUCHED") != NULL || getenv("DC_PERTURB_NOMERGE") != NULL;
        for (u32 j = 0; j < v->nw && !touched_only; j++) if (!bsearch(&v->w[3 * j], have, nw, 4, cmp_u32)) extra++;
        u32 total = nw + extra;
        /* the variant carries the seed case's switch events: the reference applied them at the same switch points (dc_switch_point), and its own
         * recorder saw no other thread (the harness has none) */
        int add_ev = hdr[0] == 0x31434344u && v->nev;
        if (add_ev) { u32 m = 0x32434344u; fwrite(&m, 4, 1, of); fwrite(b + p + 4, 1, (size_t)(q - p - 4), of); }
        else fwrite(b + p, 1, (size_t)(q - p), of);
        fwrite(&total, 4, 1, of);
        fwrite(b + wpos, 1, (size_t)nw * 12, of);
        for (u32 j = 0; j < v->nw && !touched_only; j++) {
            if (bsearch(&v->w[3 * j], have, nw, 4, cmp_u32)) continue;
            u32 w3[3] = { v->w[3 * j], v->w[3 * j + 1], v->w[3 * j + 1] };
            fwrite(w3, 4, 3, of);
        }
        fwrite(b + wend, 1, (size_t)(r - wend), of);
        if (add_ev) {
            /* the events name the seed's calls; the variant's calls are the reference's, which may make calls the seed did not (a ping that comes due)
             * or leave some out. The reference took the events of seed call k inside its own call that ref_real_call matched to k (the first of k's
             * address not yet passed): the same match maps each event to the variant's call. An event after the last call (child = the call count)
             * stays after the last call. */
            u32 *to_variant = malloc(((size_t)v->nk + 1) * 4);
            u32 next = 0;
            for (u32 k = 0; k < v->nk; k++) to_variant[k] = 0xFFFFFFFFu;
            for (u32 k2 = 0; k2 < nk; k2++) {
                u32 k = next;
                while (k < v->nk && v->kid[k].addr != kid_addr[k2]) k++;
                if (k < v->nk) { to_variant[k] = k2; next = k + 1; }
            }
            fwrite(&v->nev, 4, 1, of);
            for (u32 e = 0; e < v->nev; e++) {
                const DEvent *x = &v->ev[e];
                u32 child = x->child >= v->nk ? nk + (x->child - v->nk) : to_variant[x->child] != 0xFFFFFFFFu ? to_variant[x->child] : x->child;
                fwrite(&child, 4, 1, of); fwrite(&x->ordinal, 4, 1, of); fwrite(&x->sw, 4, 1, of); fwrite(&x->n, 4, 1, of); fwrite(x->w, 8, x->n, of);
            }
            free(to_variant);
        }
        free(kid_addr);
        free(have);
        p = r; recs++;
    }
    free(b);
    return recs;
}

/* DC_PERTURB_LOG=FILE: one line per kept variant: its index in the case file, the seed case (file:index) and what the variant changed (arguments and entry words) */
static void log_variant(int made, const DCase *c, const DCase *v, int n)
{
    const char *lf = getenv("DC_PERTURB_LOG");
    if (!lf) return;
    FILE *f = fopen(lf, "a");
    if (!f) return;
    fprintf(f, "%d\t%s:%d\tn=%d\t", made, c->file, c->idx, n);
    for (u32 i = 0; i < c->nargs; i++) if (c->a[i].bits != v->a[i].bits) fprintf(f, "arg%u 0x%llX 0x%llX;", i, (unsigned long long)c->a[i].bits, (unsigned long long)v->a[i].bits);
    for (u32 j = 0; j < c->nw; j++) if (c->w[3 * j + 1] != v->w[3 * j + 1]) fprintf(f, "w%08X 0x%X 0x%X;", c->w[3 * j] | 0x80000000u, c->w[3 * j + 1], v->w[3 * j + 1]);
    fprintf(f, "\n");
    fclose(f);
}

/* DC_COV_OUT=FILE (tools/native/targeted/seed_cases.py --regen, a build whose source under test has clang coverage counters): after each reference run,
 * one line `<case file>:<index> <failed> <path> <why>` is appended to FILE, where <path> is the set of the counters that ran (region by region, every
 * instrumented function in its order in the build: harness/dc_cov.c). seed_cases.py leaves out the functions of callees defined in the same file; two
 * runs of one case took the same path through the code under test when the rest is equal. */
/* harness/dc_cov.c, linked into a coverage build, replaces this default (a build without counters has no path signature) */
__attribute__((weak)) void dc_cov_write(FILE *f) { fputs("nocov", f); }
static void cov_record(const DCase *c, int bad)
{
    const char *out = getenv("DC_COV_OUT");
    if (!out) return;
    FILE *f = fopen(out, "a");
    if (!f) return;
    fprintf(f, "%s:%d\t%d\t", c->file, c->idx, bad);
    dc_cov_write(f);
    fprintf(f, "\t%s\n", bad ? why : "");
    fclose(f);
}

static int perturb_main(int k, int secs, int maxcases, const char *outdir, u32 want)
{
    if (!outdir) { fprintf(stderr, "dc: --perturb needs --perturb-out DIR\n"); return 2; }
    char tmp[1100], outf[1100], cmd[1200];
    snprintf(tmp, sizeof tmp, "%s/.tmp%d", outdir, (int)getpid());
    snprintf(cmd, sizeof cmd, "mkdir -p '%s' '%s'", outdir, tmp); if (system(cmd)) return 2;
    snprintf(outf, sizeof outf, "%s/%08X.dcc", outdir, want);
    FILE *of = fopen(outf, "wb"); if (!of) { perror(outf); return 2; }
    setenv("PP_CALLREC_DIR", tmp, 1);
    char fnh[16]; snprintf(fnh, sizeof fnh, "%08X", want); setenv("PP_CALLREC_FN", fnh, 1);
    setenv("PP_CALLREC_MAX", "1000000", 1);
    g_perturb_run = 1;
    g_ref_real = getenv("DC_REF_REAL_CALLEES") != NULL;
    for (const char *s = getenv("DC_REF_NOP"); s && *s && g_nrefnop < 16; ) {
        char *e; g_refnop[g_nrefnop++] = (u32)strtoul(s, &e, 16);
        if (e == s) break;
        s = *e == ',' ? e + 1 : e;
    }
    for (const char *s = getenv("DC_REF_LOG_ANSWER"); s && *s && g_nlogans < 64; ) {
        char *e; g_logans[g_nlogans++] = (u32)strtoul(s, &e, 16);
        if (*e != ',') break;
        s = e + 1;
    }
    int made = 0, tried = 0, ran = 0, fpe_dropped = 0;
    for (int i = 0; i < g_ncases; i++) {
        DCase *c = &g_cases[i];
        int isdup = 0;
        for (int j = 0; j < i; j++) if (g_cases[j].xhash == c->xhash) { isdup = 1; break; }
        if (isdup) continue;
        if (maxcases && ran >= maxcases) break;
        ran++;
        int ngroups = getenv("DC_PERTURB_EXACT") ? 0 : g_nvgroups;      /* DC_PERTURB_EXACT: the case itself only (no `dc-vary:` groups either) */
        g_nseed_pre = 0; g_seed = c;
        if (!getenv("DC_PERTURB_WHOLE_WORDS")) {   /* (a) the seed on the reference, capturing what each answered callee's words held before the call */
            int pfd[2];
            if (pipe(pfd) == 0) {
                pid_t cp = fork();
                if (cp == 0) {
                    close(pfd[0]); dup2(pfd[1], 4);
                    int fd = open("/dev/null", 1); dup2(fd, 3);
                    signal(SIGALRM, on_alarm); alarm((unsigned)secs);
                    DCase sv = *c; sv.w = malloc((size_t)c->nw * 12 + 4); memcpy(sv.w, c->w, (size_t)c->nw * 12);
                    g_seed_capture = 1;
                    (void)run_case(&sv);
                    _exit(0);
                }
                close(pfd[1]);
                SeedPre sp;
                while (read(pfd[0], &sp, sizeof sp) == (ssize_t)sizeof sp) {
                    if (g_nseed_pre == g_capseed_pre) { g_capseed_pre = g_capseed_pre ? 2 * g_capseed_pre : 256; g_seed_pre = realloc(g_seed_pre, g_capseed_pre * sizeof *g_seed_pre); }
                    g_seed_pre[g_nseed_pre++] = sp;
                }
                close(pfd[0]);
                int cst; waitpid(cp, &cst, 0);
                char srf[1200]; snprintf(srf, sizeof srf, "%s/%08X.dcc", tmp, want); unlink(srf);     /* the record the seed run wrote is not a variant */
            }
        }
        for (int n = getenv("DC_PERTURB_SELF") ? -1 : 0; n < k + ngroups; n++) {
            if (ftell(of) > (32L << 20)) break;         /* a function with big touched sets: the first 32 MB of variants */
            DCase v;
            if (n < 0) {          /* DC_PERTURB_SELF=1: the case itself is run on the reference first (seeds of targeted/synth.py: their exit words are unknown) */
                v = *c; v.w = malloc((size_t)c->nw * 12 + 4); memcpy(v.w, c->w, (size_t)c->nw * 12);
            } else if (n >= k) { if (!vary_group(c, &v, n - k)) continue; }
            else if (!perturb(c, &v, c->hash * 0x9E3779B97F4A7C15ull + (u64)n * 7919u + 1, n)) continue;
            tried++;
            pid_t pid = fork();
            if (pid == 0) {
                signal(SIGALRM, on_alarm); alarm((unsigned)secs);
                int fd = open(getenv("DC_PERTURB_DEBUG") ? "/dev/stderr" : "/dev/null", 1); dup2(fd, 3);       /* DC_PERTURB_DEBUG=1: why a variant was dropped */
                /* A variant whose reference run raises the host's Invalid Operation flag is an out-of-domain variant: the console traps there.
                 * Every thread of the game runs with the R4300 FCSR Invalid enable set (osCreateThread's 0x01000800, the game threads'
                 * 0x01000E00: nat_platform.h), so an invalid operation (0/0, inf - inf, 0 * inf, sqrt of a negative) raises the FP exception
                 * instead of producing a NaN, as does an arithmetic operand that is a NaN (the R4300 takes the Unimplemented Operation
                 * exception for a quiet NaN, always enabled, and Invalid for a signaling one), an ordered compare (c.lt, c.le, ...) with a NaN
                 * and a cvt / trunc to an integer of a NaN, an infinity or an out-of-range value (Unimplemented). The exception handler has no
                 * FPU emulation: the thread faults and the game stops. Each host source of FE_INVALID (an invalid operation, a host-signaling
                 * NaN operand = a MIPS-quiet one, an ordered compare with a NaN, a float to integer conversion out of range) is one of those
                 * traps. The console never computes a NaN, so the reference's NaN results (their sign and payload follow the host compiler's
                 * operand order) are no behaviour of the original. DC_FPE_KEEP=1 keeps such variants. */
                feclearexcept(FE_ALL_EXCEPT);
                int bad = run_case(&v);
                if (!bad && fetestexcept(FE_INVALID) && !getenv("DC_FPE_KEEP")) bad = 5;
                cov_record(c, bad);
                if (bad && getenv("DC_PERTURB_DEBUG")) fprintf(stderr, "DROP variant %d of case %d: %s\n", n, i, why);
                if (bad && getenv("DC_PERTURB_WHY")) fprintf(stderr, "variant %d bad=%d: %s\n", n, bad, why);   /* why a variant was dropped (debugging a function with no valid variants) */
                /* A write through a null-derived address (the exception vector page, 0x80000000..0x800003FF: g_cache_exception_vector) that the
                 * recorded case did not make is an out-of-domain variant, not a behaviour: the native code cannot write through a null
                 * pointer. The variant is dropped when the reference changed a word of the page the seed case did not touch. */
                if (!bad) for (u32 p = 0; p < 0x400u; p += 4) {
                    if (peek_word(g_prer, g_pres, p) == peek_word(gc_rdram, pp_scratch, p)) continue;
                    int seeded = 0;
                    for (u32 j = 0; j < c->nw; j++) if (c->w[3 * j] == p && c->w[3 * j + 2] != c->w[3 * j + 1]) { seeded = 1; break; }
                    if (!seeded) { bad = 4; break; }
                }
                _exit(bad);
            }
            int st; waitpid(pid, &st, 0);
            if (WIFEXITED(st) && WEXITSTATUS(st) == 5) fpe_dropped++;
            char rf[1200]; snprintf(rf, sizeof rf, "%s/%08X.dcc", tmp, want);
            if (getenv("DC_PERTURB_WHY")) {     /* the variant's run as the parent sees it: a signal, an exit status, the record the reference wrote or not */
                struct stat rs;
                fprintf(stderr, "variant %d of case %d: %s %d, record %s\n", n, i, WIFSIGNALED(st) ? "signal" : "exit", WIFSIGNALED(st) ? WTERMSIG(st) : WEXITSTATUS(st),
                        stat(rf, &rs) == 0 ? "written" : "not written");
            }
            if (WIFEXITED(st) && WEXITSTATUS(st) == 0 && !record_touches_low(rf, c)) {
                int wrote = append_merged(of, rf, &v);
                if (!wrote) {      /* a record this parser does not follow: copied as the recorder wrote it */
                    FILE *f = fopen(rf, "rb");
                    if (f) { char b[65536]; size_t m; while ((m = fread(b, 1, sizeof b, f)) > 0) fwrite(b, 1, m, of); fclose(f); wrote = 1; }
                }
                for (int q = 0; q < wrote; q++) { log_variant(made, c, &v, n); made++; }
            }
            unlink(rf);
            free(v.w);
        }
    }
    fclose(of);
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", tmp); (void)!system(cmd);
    printf("PERTURB 0x%08X %s variants=%d valid=%d from %d cases fpe_invalid=%d\n", want, g_info->name, tried, made, ran, fpe_dropped);
    return made ? 0 : 3;
}

/* A busy-wait of the function under test (pp_spin) ends by what its callees answer (a recorded result of the polled call); the harness has no
 * other thread to hand the time to, so the hook only guards against a wait that no answer ends. */
static void dc_spin_hook(void)
{
    static unsigned spins;

    if (++spins > 1000000u) pp_fault("busy-wait that no answered call ends", 0);
    dc_switch_point(0xFFFFFFF0u);
}

int main(int argc, char **argv)
{
    int verbose = 0, xfirst = 0, secs = 20, maxcases = 0, nperturb = 0; u32 want = 0; const char *pert_out = NULL, *skip = NULL; int nfiles = 0; const char *files[4096];
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose = 1;
        else if (!strcmp(argv[i], "-x")) xfirst = 1;
        else if (!strcmp(argv[i], "-t") && i + 1 < argc) secs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) maxcases = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--perturb") && i + 1 < argc) nperturb = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--park")) g_park = 1;
        else if (!strcmp(argv[i], "--skip") && i + 1 < argc) skip = argv[++i];
        else if (!strcmp(argv[i], "--perturb-out") && i + 1 < argc) pert_out = argv[++i];
        else if (!strcmp(argv[i], "--keep") && i + 1 < argc) parse_keep(argv[++i]);
        else if (!strcmp(argv[i], "--relocate") && i + 1 < argc) parse_relocate(argv[++i]);
        else if (!strcmp(argv[i], "--relocate-ptrs") && i + 1 < argc) parse_relocate_ptrs(argv[++i]);
        else if (!strcmp(argv[i], "--const") && i + 1 < argc) parse_const(argv[++i]);
        else if (!strcmp(argv[i], "--fill") && i + 1 < argc) parse_fill(argv[++i]);
        else if (!strcmp(argv[i], "--fill-overlay") && i + 1 < argc) parse_fill_overlay(argv[++i]);
        else if (!strcmp(argv[i], "--inline") && i + 1 < argc) parse_inline(argv[++i]);
        else if (!strcmp(argv[i], "--inline-queue") && i + 1 < argc) parse_inline_queue(argv[++i]);
        else if (!strcmp(argv[i], "--objects") && i + 1 < argc) g_objects = argv[++i];
        else if (!strcmp(argv[i], "--vary") && i + 1 < argc) parse_vary(argv[++i]);
        else if (!strcmp(argv[i], "--direct") && i + 1 < argc) parse_direct(argv[++i]);
        else if (!strcmp(argv[i], "--answer") && i + 1 < argc) parse_answer(argv[++i]);
        else if (!strcmp(argv[i], "--answer-ptr") && i + 1 < argc) parse_answer_ptr(argv[++i]);
        else if (!strcmp(argv[i], "--callback") && i + 1 < argc) parse_callback(argv[++i]);
        else if (!strcmp(argv[i], "--answer-bytes") && i + 1 < argc) parse_answer_bytes(argv[++i]);
        else if (!strcmp(argv[i], "--fn") && i + 1 < argc) want = (u32)strtoul(argv[++i], NULL, 16);
        else if (argv[i][0] == '-') { fprintf(stderr, "dc: unknown option %s\n", argv[i]); return 2; }
        else if (nfiles < 4096) files[nfiles++] = argv[i];
    }
    if (getenv("DC_PARK")) g_park = 1;
    install_callback_stubs();
    if (!want) { fprintf(stderr, "usage: dc_bin [-v] [-x] [-t SECONDS_PER_CASE] [-n MAXCASES] --fn 0xADDR FILE.dcc ...   (-t is the time limit of one case, not a thread count)\n"); return 2; }
    g_info = dc_find(want);
    if (!g_info) { fprintf(stderr, "dc: no registry entry for 0x%08X in this build\n", want); return 2; }
    for (int i = 0; i < nfiles; i++) if (load_file(files[i], want) < 0) return 2;
    sessions_prepare();
    gc_rdram_init(); pp_rt_init();
    /* the resources folder ($RUSH_RESOURCES) that the loaders of a callee running for real read (the language strings race_load_slots_reset loads, a
     * resource request): the game opens it at its first cartridge read (core/pi_map.c), the harness makes none */
    if (gc_res_open && gc_res_is_open && !gc_res_is_open() && getenv("RUSH_RESOURCES")) gc_res_open(getenv("RUSH_RESOURCES"));
    pp_spin_hook = dc_spin_hook;
    nat_switch_hook = dc_native_switch;
    g_prer = malloc(GC_RDRAM_SIZE); g_pres = malloc(PP_SCRATCH_SIZE);
    pp_prefer_ports = 0;          /* every call the function makes goes to dc_unported_call */
    nat_harness_replay = 1;       /* game/native/nat_stage.h NAT_HARNESS(): the converted function replays its staged calls */
    int pass = 0, fl = 0, dup = 0, ran = 0, nskip = 0;
    if (nperturb) return perturb_main(nperturb, secs, maxcases, pert_out, want);
    for (int i = 0; i < g_ncases; i++) {
        DCase *c = &g_cases[i];
        int isdup = 0;
        for (int j = 0; j < i; j++) if (g_cases[j].xhash == c->xhash) { isdup = 1; break; }
        if (isdup) { dup++; continue; }
        if (skip) { char h[24]; snprintf(h, sizeof h, "%016llx", (unsigned long long)c->hash); if (strstr(skip, h)) { nskip++; continue; } }
        if (maxcases && ran >= maxcases) break;
        { const char *nf = getenv("DC_NOFORK");          /* DC_NOFORK=<case hash>: only that case, in this process (debugger) */
          if (nf && strcmp(nf, "1")) { char h[24]; snprintf(h, sizeof h, "%016llx", (unsigned long long)c->hash); if (!strstr(nf, h)) continue; } }
        ran++;
        int fds[2];
        if (pipe(fds)) { perror("pipe"); return 2; }
        fflush(stdout); fflush(stderr);
        pid_t pid = getenv("DC_NOFORK") ? 0 : fork();       /* DC_NOFORK=1 or =<case hash>: run the (selected) case in this process, for a debugger */
        if (pid == 0) {
            close(fds[0]); dup2(fds[1], 3); signal(SIGALRM, on_alarm); alarm((unsigned)secs);
            { char tag[400]; snprintf(tag, sizeof tag, "%08X %s:%d %016llx", want, c->file, c->idx, (unsigned long long)c->hash); setenv("DC_CASE_TAG", tag, 1); }   /* the case of the importer's extent log (DC_ARRAY_LOG) */
            int bad = run_case(c);
            alarm(0);
            if (bad && getenv("DC_NOFORK")) fprintf(stderr, "NOFORK FAIL %s\n", why);       /* no parent reads the pipe in this mode */
            else if (bad) (void)!write(3, why, strlen(why));
            if (getenv("DC_PROFILE")) exit(bad);      /* coverage runs (diffcheck --mutate) need the profile written */
            _exit(bad);
        }
        close(fds[1]);
        char buf[16400]; ssize_t n = 0, m;
        while ((m = read(fds[0], buf + n, sizeof buf - 1 - (size_t)n)) > 0 && n < (ssize_t)sizeof buf - 2) n += m;
        buf[n > 0 ? n : 0] = 0; close(fds[0]);
        int st; waitpid(pid, &st, 0);
        int bad = !(WIFEXITED(st) && WEXITSTATUS(st) == 0);
        if (bad) {
            fl++;
            if (WIFSIGNALED(st)) snprintf(buf, sizeof buf, "crashed (signal %d)", WTERMSIG(st));
            printf("CASE %08X #%u %s:%d hash=%016llx FAIL %s\n", want, c->seq, c->file, c->idx, (unsigned long long)c->hash, buf);
            if (xfirst) break;
        } else {
            pass++;
            if (verbose) printf("CASE %08X #%u %s:%d hash=%016llx PASS\n", want, c->seq, c->file, c->idx, (unsigned long long)c->hash);
        }
    }
    printf("SUMMARY 0x%08X %s cases=%d pass=%d fail=%d dup=%d skipped=%d\n", want, g_info->name, ran, pass, fl, dup, nskip);
    return ran == 0 ? 3 : fl ? 1 : 0;
}
