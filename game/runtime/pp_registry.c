/* gamecore/ported/rt/pp_registry.c — pp_call dispatch for ported functions
 * (docs/058). Shared by the validation and the production build; the only
 * difference between them is which pp_unported_call() is linked:
 *   pp_fallback_rom.c  (validation): unported callee runs as ROM code in mipsi
 *   pp_fallback_stub.c (production): unported callee is a LOUD stub
 *
 * Production (docs/071): the table is the merged registry_prod.c (wave 1 +
 * wave 2, tools/port/merge.py) and pp_rt_init() / the first pp_call install
 * the hand adapters (pp_registry_init_hook -> pp_hand_install).
 *
 * Dispatch order for pp_call(addr, ...), when pp_prefer_ports:
 *   1. hand-port adapter (hand/hand_adapters.c, if pp_hand_install()ed and
 *      pp_use_hand)
 *   2. override (overrides/NAME.c) or generated port (gen/) — the registry
 *      table gen/registry.c holds exactly one of the two per address
 *   3. pp_unported_call()
 * Every thunk receives PP_MAXARGS PPArgs (zero-filled past the caller's n) and
 * the caller's count in pp_cur_nargs (docs/073 sec. 5). Overlay-range ports
 * (0x8038A400..0x803BB380) dispatch through pp_ovl_dispatch(): they are the
 * function at their address only while their code image is resident (game
 * flags 0x8011ED00 / 0x8011ED04), docs/073 sec. 1.
 */
#include "pp_rt.h"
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
PPRet pp_run_port(const PPPortInfo *p, const PPArg *args)
{
    if (pp_port_reach_hook) pp_port_reach_hook(p);
    const PPPortInfo *sv = pp_cur_port;
    u32 se = pp_cur_entry_sp, st = pp_frame_top, sr = pp_frame_rom_sp, ssp = pp_sp;
    int sn = pp_cur_nargs;
    pp_cur_port = p;
    pp_cur_entry_sp = pp_frame_top = pp_sp;
    pp_frame_rom_sp = 0;
    pp_cur_nargs = pp_call_nargs >= 0 ? pp_call_nargs : (int)strlen(p->sig ? p->sig : "");
    pp_call_nargs = -1;
    PPRet r = p->fn(args);
    pp_sp = ssp;     /* a port leaves pp_sp as it found it (no-op for balanced frames); releases the
                      * stack scratch of battle entries (bx_scratch_alloc under BX_ON_PP, batch 14) */
    pp_cur_port = sv;
    pp_cur_entry_sp = se;
    pp_frame_top = st;
    pp_frame_rom_sp = sr;
    pp_cur_nargs = sn;
    return r;
}
void pp_port_reset(void) { pp_cur_port = NULL; pp_cur_entry_sp = 0; pp_frame_top = 0; pp_frame_rom_sp = 0; pp_cur_nargs = 0; pp_call_nargs = -1; }

/* ---- overlay-aware dispatch (pp_rt.h, docs/073 sec. 1) -------------------- */
int pp_ovl_resident(void)
{
    int a = pp_ld_s8(PP_OVL_FLAG_A) != 0, b = pp_ld_s8(PP_OVL_FLAG_B) != 0;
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

