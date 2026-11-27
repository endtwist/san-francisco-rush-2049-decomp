/*
 * pp_rt — runtime helpers of the game functions: the fault exit (pp_fault), the MIPS conversion / division semantics (pp_f2i_*, pp_div_*) and
 * the busy-wait hand-off (pp_spin): pp_rt.c, linked into the production library.
 *
 * Test and tool infrastructure lives in its own headers, which no production source includes: the call registry by ROM address (PPArg, pp_call_*,
 * PPPortInfo: runtime/pp_registry.h), the shadow stacks' N64 view and frames (runtime/pp_shadow.h) and the accessors by N64 address
 * (runtime/pp_mem.h).
 *
 * The shadow stacks of the threads (pp_scratch, pp_sp) are still declared here while the boot kernel saves and restores pp_sp per thread; they
 * move to pp_shadow.{h,c} with the last production user.
 *
 * ROM: none (C helper)
 */
#ifndef PP_RT_H
#define PP_RT_H
#include "core.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define PP_SCRATCH_SIZE 0x00040000u                     /* the shadow stacks: 256 KB */
extern u8 *pp_scratch;                                  /* the shadow stacks' PP_SCRATCH_SIZE bytes (pp_rt.c; an oracle may place them in its interpreter's memory) */
extern u8 *pp_sp;                                       /* shadow stack pointer, into pp_scratch */
extern u8 *pp_frame_top, *pp_frame_rom_sp;              /* frame bookkeeping of the harness frames (pp_shadow.h) */
#define PP_STACK_TOP (pp_scratch + 0x3FF00u)            /* default shadow sp */
void pp_rt_init(void);              /* idempotent; sets pp_sp (pp_rt.c) */
void pp_fault(const char *what, u32 addr);   /* longjmps if armed, else fatal */

/* MIPS semantics the host C would otherwise leave undefined.
 * float->int: IDO emits cvt.w.s/d (or trunc.w) under round-to-zero. An
 * out-of-range, infinite or NaN source does NOT give the IEEE 0x7FFFFFFF on the
 * R4300: the FPU raises the unmaskable Unimplemented Operation exception and
 * libultra's __osException stops the faulting thread (panic path ROM
 * ROM: 0x8000CEAC, OS_EVENT_FAULT): the game dies. The port does the same: a loud
 * fault (the oracle sees REF and CAND both fault).
 * Narrow destinations take the low bits of the word (sh/sb). */
#define PP_CVT_INRANGE(v) ((v) > -2147483649.0 && (v) < 2147483648.0)
static inline s32 pp_f2i_s32(f64 v) {
    if (!PP_CVT_INRANGE(v)) pp_fault("FPE: float->int conversion out of range / NaN (R4300 Unimplemented Operation; the game thread stops)", 0);
    return (s32)v; }
static inline s16 pp_f2i_s16(f64 v) { return (s16)pp_f2i_s32(v); }
static inline s8  pp_f2i_s8 (f64 v) { return (s8)pp_f2i_s32(v); }
/* IDO's float->unsigned sequence (ROM: e.g. 0x800F5DF0): ctc1 RZ; cvt.w; FCSR
 * flags (andi 0x78) clear -> the word, except a negative one gives 0xFFFFFFFF
 * (bltz). Its other arm (flags set: retry on v - 2^31, OR bit 31) is written
 * for IRIX, whose kernel emulates the trapped conversion; on the R4300 the
 * first cvt.w of |v| >= 2^31 / NaN traps (Unimplemented Operation) before the
 * flag test, so that arm is never reached alive: fault, as the ROM does.
 * IDO uses it for every unsigned destination (u8/u16 stores take the low bits). */
static inline u32 pp_f2i_u32(f64 v) {
    if (!PP_CVT_INRANGE(v)) pp_fault("FPE: float->unsigned conversion out of range / NaN (R4300 Unimplemented Operation; the game thread stops)", 0);
    { s32 w = (s32)v; return w < 0 ? 0xFFFFFFFFu : (u32)w; } }
static inline u16 pp_f2i_u16(f64 v) { return (u16)pp_f2i_u32(v); }
static inline u8  pp_f2i_u8 (f64 v) { return (u8)pp_f2i_u32(v); }
#define pp_cv_s32 pp_f2i_s32
#define pp_cv_s16 pp_f2i_s16
#define pp_cv_u32 pp_f2i_u32
/* div/rem: IDO guards /0 with `break 7` (game would crash); INT_MIN/-1
 * leaves INT_MIN. Host: report /0 as a fault, define the overflow case. */
static inline s32 pp_div_s32(s32 a, s32 b) { if (!b) pp_fault("division by zero", 0);
    return (a == INT32_MIN && b == -1) ? a : a / b; }
static inline s32 pp_rem_s32(s32 a, s32 b) { if (!b) pp_fault("division by zero", 0);
    return (b == -1) ? 0 : a % b; }
static inline u32 pp_div_u32(u32 a, u32 b) { if (!b) pp_fault("division by zero", 0); return a / b; }
static inline u32 pp_rem_u32(u32 a, u32 b) { if (!b) pp_fault("division by zero", 0); return a % b; }

/* busy-waits: the ROM spins on a value another thread or the hardware changes (e.g. `beql t9,v0,self`).
 * A port calls pp_spin() once per iteration. The boot kernel sets pp_spin_hook = boot_os_spin, which delivers the
 * next hardware event / lets the other N64 threads run; with no hook (the oracles: a single-threaded ROM side would
 * spin forever too) it faults, so a case that reaches a spin is INVALID instead of hanging. */
extern void (*pp_spin_hook)(void);
void pp_spin(void);
#endif
