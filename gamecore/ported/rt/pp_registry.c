/* gamecore/ported/rt/pp_registry.c — pp_call dispatch for ported functions
 * (docs/058). Shared by the validation and the production build; the only
 * difference between them is which pp_unported_call() is linked:
 *   pp_fallback_rom.c  (validation): unported callee runs as ROM code in mipsi
 *   pp_fallback_stub.c (production): unported callee is a LOUD stub
 *
 * Dispatch order for pp_call(addr, ...), when pp_prefer_ports:
 *   1. hand-port adapter (hand/hand_adapters.c, if pp_hand_install()ed and
 *      pp_use_hand)
 *   2. override (overrides/NAME.c) or generated port (gen/) — the registry
 *      table gen/registry.c holds exactly one of the two per address
 *   3. pp_unported_call()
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

void pp_rt_init(void)
{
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
PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    if (pp_prefer_ports) {
        const PPPortInfo *p = pp_lookup(addr);
        if (p) { pp_port_calls++; return p->fn(args); }
    }
    pp_unported_calls++;
    return pp_unported_call(addr, sig, label, n, args);
}

#define COLLECT() PPArg a[16]; va_list ap; va_start(ap, n); \
    for (int i = 0; i < n && i < 16; i++) a[i] = va_arg(ap, PPArg); va_end(ap)
void pp_call_v(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); pp_call(addr, sig, label, n, a); }
u32  pp_call_i(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).i; }
f32  pp_call_f(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).f; }
f64  pp_call_d(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); return pp_call(addr, sig, label, n, a).d; }
u64  pp_call_l(u32 addr, const char *sig, const char *label, int n, ...) { COLLECT(); PPRet r = pp_call(addr, sig, label, n, a);
    return (u64)r.i << 32 | r.i2; }
