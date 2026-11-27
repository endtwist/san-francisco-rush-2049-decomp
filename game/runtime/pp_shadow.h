/*
 * pp_shadow — the N64 view of the shadow stacks, for test and tool infrastructure (the call registry, the shims, the validation fallback, the
 * oracles, diffcheck): no production source includes it.
 *
 * The shadow stacks of the harness are the bytes pp_scratch, which the recordings place at physical 8 MB, N64 addresses
 * PP_SCRATCH_N64..+PP_SCRATCH_SIZE, just above RDRAM. A harness frame (PP_FRAME / PP_FRAME_ROM) is a block of those bytes named by its N64
 * address, which ROM code run in the validation interpreter and the accessors (pp_mem.h) understand.
 *
 * ROM: none (C helper)
 */
#ifndef PP_SHADOW_H
#define PP_SHADOW_H
#include "pp_rt.h"
#include "../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_rdram, gc_mem_ops) */

#define PP_SCRATCH_SIZE 0x00040000u                     /* the shadow stacks: 256 KB */
extern u8 *pp_scratch;                                  /* the shadow stacks' PP_SCRATCH_SIZE bytes (pp_shadow.c; an oracle may place them in its interpreter's memory) */
extern u8 *pp_sp;                                       /* shadow stack pointer, into pp_scratch */
extern u8 *pp_frame_top, *pp_frame_rom_sp;              /* frame bookkeeping of the harness frames */
#define PP_STACK_TOP (pp_scratch + 0x3FF00u)            /* default shadow sp */
void pp_rt_init(void);              /* idempotent; sets pp_sp (pp_shadow.c) */

#define PP_SCRATCH_N64  0x80800000u                     /* N64 address of pp_scratch[0] */
#define PP_MEM_SIZE     (GC_RDRAM_SIZE + PP_SCRATCH_SIZE)
#define PP_STACK_TOP_N64 (PP_SCRATCH_N64 + 0x3FF00u)    /* N64 address of PP_STACK_TOP */

/* the N64 address of a shadow-stack pointer (NULL: 0), and back */
static inline u32 pp_shadow_n64(const u8 *p) { return p ? PP_SCRATCH_N64 + (u32)(p - pp_scratch) : 0u; }
static inline u8 *pp_shadow_at(u32 n64) { return n64 ? pp_scratch + (n64 - PP_SCRATCH_N64) : NULL; }
static inline u32 pp_sp_n64(void) { return pp_shadow_n64(pp_sp); }
static inline void pp_sp_set_n64(u32 n64) { pp_sp = pp_shadow_at(n64); }

u8  *pp_p_slow(u32 a, u32 n);       /* the mirror or shadow-stack bytes of N64 address a (pp_shadow.c; the accessors' fast path falls back to it) */
void pp_shim_bzero(u32 p, s32 n);   /* bzero (ROM: 0x80008590) of an N64 address range (pp_shadow.c): the shims */

/* shadow stack frame: allocated in the scratch region, released at scope exit */
/* pp_frame_top: pp_sp just above the innermost live shadow frame (its
 * caller's sp); pp_frame_rom_sp: pp_sp of the innermost live frame if that
 * frame was declared ROM-exact (PP_FRAME_ROM), else NULL. Maintained by the
 * frame macros and pp_run_port; the validation fallback uses them to place a
 * ROM callee at the ROM's own sp (rt/pp_fallback_rom.c pp_fallback_sp).
 *   PP_FRAME(fp, size)      packed shadow frame (generated ports, most hand
 *                           ports): locals from fp upward, no outgoing area
 *   PP_FRAME_ROM(fp, size)  the ROM's own frame: size = the function's
 *                           `addiu sp,sp,-size`, locals at the ROM's sp
 *                           offsets, the o32 outgoing-argument area at its
 *                           bottom free -> ROM callees run at pp_sp exactly
 * fp is the frame's N64 address. */
typedef struct { u8 *sp, *top, *rom; } pp_frame_save_;
static inline void pp_pop_(pp_frame_save_ *saved) { pp_sp = saved->sp; pp_frame_top = saved->top; pp_frame_rom_sp = saved->rom; }
#define PP_FRAME(fp, size) \
    pp_frame_save_ _pp_saved __attribute__((cleanup(pp_pop_))) = { pp_sp, pp_frame_top, pp_frame_rom_sp }; \
    u32 fp = (pp_frame_top = pp_sp, pp_frame_rom_sp = NULL, pp_sp_set_n64((pp_sp_n64() - (u32)(size)) & ~7u), pp_sp_n64())
#define PP_FRAME_ROM(fp, size) \
    pp_frame_save_ _pp_saved __attribute__((cleanup(pp_pop_))) = { pp_sp, pp_frame_top, pp_frame_rom_sp }; \
    u32 fp = (pp_frame_top = pp_sp, pp_sp_set_n64((pp_sp_n64() - (u32)(size)) & ~7u), pp_frame_rom_sp = pp_sp, pp_sp_n64())
#endif
