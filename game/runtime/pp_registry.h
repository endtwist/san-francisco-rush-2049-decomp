/*
 * pp_registry — declarations of the call registry by ROM address (test and tool infrastructure: pp_registry.c, registry_prod.c, the hand-adapter
 * tables, the shims, the oracles, diffcheck). The production library neither includes this header nor links the registry
 * (runtime/Makefile prodlink).
 *
 * ROM: none (C helper)
 */
#ifndef PP_REGISTRY_H
#define PP_REGISTRY_H
#include "pp_rt.h"
#include "pp_shadow.h"

/* cross-function calls (o32 argument classes: i=32-bit int/ptr, f=float,
 * d=double, l=64-bit int) */
typedef struct { char k; union { u32 i; f32 f; f64 d; u64 l; } v; } PPArg;
static inline PPArg pp_ai(u32 v) { PPArg a; a.k = 'i'; a.v.i = v; return a; }
static inline PPArg pp_af(f32 v) { PPArg a; a.k = 'f'; a.v.f = v; return a; }
static inline PPArg pp_ad(f64 v) { PPArg a; a.k = 'd'; a.v.d = v; return a; }
static inline PPArg pp_al(u64 v) { PPArg a; a.k = 'l'; a.v.l = v; return a; }
typedef struct { u32 i; u32 i2; f32 f; f64 d; } PPRet;
/* every thunk sees PP_MAXARGS PPArgs. pp_call_* collect up
 * to PP_MAXARGS (a vararg callee such as text_printf 0x800BE9E8 may take 17
 * words) and zero-fill the rest ('i' 0), so a thunk reading past the caller's
 * count reads 0, never stack garbage; pp_call() pads a shorter caller array
 * the same way. A call with more than PP_MAXARGS arguments is fatal. */
#define PP_MAXARGS 32
PPRet pp_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
void  pp_call_v(u32 addr, const char *sig, const char *label, int n, ...);
u32   pp_call_i(u32 addr, const char *sig, const char *label, int n, ...);
f32   pp_call_f(u32 addr, const char *sig, const char *label, int n, ...);
f64   pp_call_d(u32 addr, const char *sig, const char *label, int n, ...);
u64   pp_call_l(u32 addr, const char *sig, const char *label, int n, ...);

/* ---- registry ------------------------------------------------------------
 * One PPPortInfo per implementation. origin: 'g' generated (gen/), 'o'
 * override (overrides/), 'h' hand-port adapter (hand/). */
typedef PPRet (*pp_thunk)(const PPArg *args);
typedef struct {
    const char *name; u32 addr; const char *sig; char ret; int rbits; pp_thunk fn; char origin;
} PPPortInfo;
/* gen/registry.c: every generated-or-override port, sorted by addr, NULL end */
extern const PPPortInfo *const pp_registry[];
extern const int pp_registry_count;
/* Hand-port adapters (hand/hand_adapters.c, optional): hand ports that run on
 * the mirror. Hand ports are PRIMARY: once installed (pp_hand_install(), which
 * sets pp_hand_table), dispatch prefers them. NULL = none installed. */
extern const PPPortInfo *const *pp_hand_table;
void pp_hand_install(void);                       /* defined in hand_adapters.c */
/* Hand-port auto-discovery: every game/<subsystem>/<key>_adapters.c
 * (key = [a-z0-9_]+, not "hand") is compiled into the validation build and its
 *     const PPPortInfo *const *hand_<key>_register(void);
 * (a NULL-terminated table: same addr/sig/ret as the generated pp_info_<name>
 * if any, origin 'h') is merged by pp_hand_install() after the built-ins of
 * hand_adapters.c. The Makefile generates the call list from the glob; nobody
 * edits hand_adapters.c to add a lane. An entry for an address already present
 * replaces it (and says so on stderr). Hand-port sources an adapter needs:
 * #include them into the adapter TU, or list them in hand/<key>_adapters.mk as
 * `HAND_SRCS += $(GC)/<dir>/<file>.c`. The oracle also links the host shims
 * (shims/, pp_shim_lookup) for adapters that dispatch through them. */
void pp_hand_add(const PPPortInfo *info);
void pp_hand_add_list(const PPPortInfo *const *list);   /* NULL-terminated */
/* registration provenance (shipped-port audit: tools/playable/run --list-ports):
 * pp_hand_add_list_from records SRC for every entry of the list; pp_hand_set_source(SRC)
 * labels every later pp_hand_add / pp_hand_add_list until pp_hand_set_source(NULL);
 * pp_hand_source() reads an entry's label back (NULL: *pc = code address of the
 * registering call). Returns 0 when info is not in the table. */
void pp_hand_add_list_from(const char *src, const PPPortInfo *const *list);
void pp_hand_set_source(const char *src);
int pp_hand_source(const PPPortInfo *info, const char **src, const void **pc);
int pp_hand_count(void);
/* hand entries that replaced an earlier hand entry at the same address (two
 * lanes registering one ROM function): the registry check (test/regcheck.c)
 * fails on any. Returns the count; fills up to max pairs. */
int pp_hand_replacements(const PPPortInfo **was, const PPPortInfo **now, int max);
/* Registry start-up (test infrastructure: the production library has no registry). pp_registry_start() -- and the first pp_call if
 * nobody called it -- runs pp_rt_init() and pp_registry_init_hook() once. pp_registry.c has a weak no-op; registry_prod.c defines it as
 * pp_hand_install(), so a program that links the registry tables dispatches hand > registry > fallback. The wave-1 validation builds keep
 * the no-op and install (or not) explicitly. */
void pp_registry_start(void);
void pp_registry_init_hook(void);

const PPPortInfo *pp_lookup(u32 addr);            /* dispatch target or NULL */
const PPPortInfo *pp_lookup_generated(u32 addr);  /* gen/override only */
const PPPortInfo *pp_lookup_hand(u32 addr);       /* hand adapter only */
const PPPortInfo *pp_lookup_name(const char *name);

/* Dispatch policy. 1 (default, production): a callee with a C port runs as C.
 * 0 (oracle isolation): every pp_call goes to pp_unported_call (ROM in the validation interpreter),
 * so a REF/CAND diff isolates the function under test.
 * pp_use_hand: 1 (default) hand adapters win over generated code. */
extern int pp_prefer_ports;
extern int pp_use_hand;
extern long pp_port_calls, pp_unported_calls;

/* The port currently running (set by pp_call / pp_run_port, NULL outside any)
 * and pp_sp at its entry: the validation fallback derives the ROM callee's
 * stack pointer from them (rt/pp_fallback_rom.c). Drivers that
 * call a port's thunk directly use pp_run_port(); after a longjmp out of a port
 * call pp_port_reset(). */
extern const PPPortInfo *pp_cur_port;
extern u32 pp_cur_entry_sp;
PPRet pp_run_port(const PPPortInfo *p, const PPArg *args);
/* optional observer of every port entry through pp_run_port / pp_call (NULL = off):
 * tools/port/bootcap.c records which ports a booted game reaches */
extern void (*pp_port_reach_hook)(const PPPortInfo *p);
void pp_port_reset(void);
/* argument count the CALLER passed to the running port (pp_call's n; for a
 * driver calling pp_run_port directly: pp_call_nargs if set >= 0 just before,
 * else strlen(sig)). Vararg ports and the overlay dispatch read it. */
extern int pp_cur_nargs, pp_call_nargs;

/* ---- overlay-aware dispatch ----------------------------
 * Two code images share 0x8038A400..0x803BB380: image A (front end, ROM
 * *(0x8002B020), loader flag s8 0x8011ED00 "Start") and image B (battle / stunt
 * HUD, weapons, *(0x8002B024), flag s8 0x8011ED04 "Extra"); the game's own
 * loader PrevMaxPath 0x800A11E4 sets the flag after inflating the image and the
 * unloader clears it. A `jal` into the region runs whatever image is resident,
 * so a port of an overlay function is only that function while its image is
 * resident. pp_ovl_resident() reads the game's flags (0 none, 1 A, 2 B);
 * pp_ovl_dispatch(image, fn, a) runs fn when `image` is resident, else hands
 * the call to pp_unported_call with the caller's arguments (validation: the
 * resident ROM bytes run in mipsi; production: loud stub). Callers of an
 * overlay address pass the ROM's full o32 register state (regcheck accepts
 * extra arguments there: the callee is image-dependent). */
#define PP_OVL_LO 0x8038A400u
#define PP_OVL_HI 0x803BB380u
int pp_ovl_resident(void);
PPRet pp_ovl_dispatch(int image, pp_thunk fn, const PPArg *args);

/* Fallback for an address with no port (or pp_prefer_ports == 0).
 * pp_fallback_rom.c (validation) / pp_fallback_stub.c (production). */
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
/* production stub sink counters (rt/pp_fallback_stub.c):
 * pp_stub_stats = CUMULATIVE per-address calls since process start (never
 * reset: a frame loop cannot hide a stub); pp_stub_frame_stats = calls since
 * the last pp_stub_frame_mark() (the per-frame view). pp_stub_stats_reset()
 * is kept for old callers and only starts a new per-frame window. */
int pp_stub_stats(u32 *addr, long *count, const char **label, int max);
int pp_stub_frame_stats(u32 *addr, long *count, const char **label, int max);
void pp_stub_frame_mark(void);
void pp_stub_stats_reset(void);

/* IPA register-parameter maps of -O3 group-internal ROM functions, used by
 * the validation fallback when a port calls one of them as ROM code. */
void pp_set_ipa_map(u32 addr, const char *map);
#endif
