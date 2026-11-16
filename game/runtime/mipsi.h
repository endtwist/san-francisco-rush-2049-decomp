/* gamecore/ported/rt/mipsi.[ch]: verbatim copy of gamecore/physics/test/mipsi.[ch]
 * (validation-only; never linked into the production ported library).
 *
 * mipsi — minimal R4300 (MIPS III) user-mode interpreter used ONLY as a
 * validation oracle. Copied from gamecore/battle/test/mipsi.[ch] (battle
 * workstream) into gamecore/physics/test for the physics oracle; local
 * change: mipsi_wlo/mipsi_whi record the RDRAM range written (so the oracle
 * can prove the ROM code wrote nothing outside the compared window).
 *
 * It executes the ORIGINAL ROM machine code that is resident in a real
 * RDRAM dump (main @0x80086A50 + image B @0x8038A400), so a decompiled C
 * function can be diffed against the original on the same start state.
 * It is NOT part of the shipped recomp (the recomp never emulates).
 *
 * Memory model: one flat big-endian byte array shared with the C side
 * (bx_mem in battle_mem.h). KSEG0/KSEG1 addresses map to phys & 0x1FFFFFFF.
 * Physical 0x00000000-0x007FFFFF = RDRAM (8 MB dump), 0x00800000-0x0083FFFF
 * = oracle scratch (stack + arg buffers, never compared). Anything else
 * (MMIO) reads 0 and writes are dropped and counted.
 */
#ifndef MIPSI_H
#define MIPSI_H
#include <stdint.h>

#define MIPSI_RAM_SIZE   0x00800000u
#define MIPSI_MEM_SIZE   0x00840000u   /* RDRAM + oracle scratch */
#define MIPSI_STACK_TOP  0x8083FF00u   /* oracle stack (scratch region) */
#define MIPSI_RET_MAGIC  0x8083FFF0u   /* return address sentinel */

typedef struct MipsCpu {
    uint64_t r[32];
    uint64_t hi, lo;
    uint32_t f[32];        /* FR=0: doubles live in even/odd pairs */
    uint32_t fcr31;
    uint32_t pc;
    uint64_t icount;
    uint64_t mmio_writes;
    int      fault;        /* nonzero after an unimplemented op / bad addr */
    char     fault_msg[160];
} MipsCpu;

/* Hook: called when execution reaches `addr` (function entry). The hook may
 * read args from cpu->r[4..7] / stack, write v0/f0 and return 1 to perform an
 * immediate `jr ra` (C replaces the function), 0 to run the MIPS, or 2 to stop
 * the whole mipsi_call right here (cpu left at the entry: used for capture). */
typedef int (*mipsi_hook_fn)(MipsCpu *cpu, uint32_t addr, void *user);
/* Call observer: called at every jal/jalr with the target (args in a0-a3). */
typedef void (*mipsi_call_fn)(MipsCpu *cpu, uint32_t target, uint32_t site, void *user);

extern uint8_t *mipsi_mem;
/* lowest / highest+1 physical RDRAM byte written (< MIPSI_RAM_SIZE only);
 * reset by the caller. */
extern uint32_t mipsi_wlo, mipsi_whi;                /* MIPSI_MEM_SIZE bytes, big-endian */

void mipsi_init(MipsCpu *cpu);
void mipsi_set_hook(uint32_t addr, mipsi_hook_fn fn, void *user);
void mipsi_clear_hooks(void);
void mipsi_del_hook(uint32_t addr);         /* remove one entry hook */
void mipsi_set_call_observer(mipsi_call_fn fn, void *user);

/* Run function `addr` with integer args a0..a3 (+ optional stack args /
 * float args set by the caller beforehand) until it returns. Returns 0 on a
 * clean return, -1 on fault or instruction budget exhaustion. */
int mipsi_call(MipsCpu *cpu, uint32_t addr, uint64_t budget);

uint32_t mipsi_phys(uint32_t vaddr, int *ok);

/* docs/059 additions (all default off / NULL):
 * data observers (instruction fetches are not reported): phys address, width,
 * fp = 1 (lwc1) / 2 (ldc1) / 0; mipsi_mmio_n counts KSEG1 accesses (MMIO is
 * silent in mipsi but faults in the C mirror). */
extern void (*mipsi_rd_hook)(uint32_t phys, int sz, int fp);
extern void (*mipsi_wr_hook)(uint32_t phys, int sz);
extern unsigned long mipsi_mmio_n;
/* KSEG1 store observer: virtual address, width (1/2/4), value (batch 16 lane A, docs/119) */
extern void (*mipsi_mmio_wr_hook)(uint32_t vaddr, int sz, uint32_t v);
/* ROM-side coverage of one PC range [mipsi_cov_lo, mipsi_cov_lo + mipsi_cov_n):
 * mipsi_cov[(pc - lo) / 4] |= 1 executed, |= 2 branch taken, |= 4 branch not
 * taken (any branch/jump; the oracle counts only conditional ones). */
extern uint8_t *mipsi_cov;
extern uint32_t mipsi_cov_lo, mipsi_cov_n;
/* per-case C-side watchdog (mipsi.c, docs/059 sec. 15): env PP_CASE_SECONDS
 * (CPU seconds per armed C run, default 60, 0 = off); installed by the first
 * mipsi_call; mipsi_wd_fired counts the C runs it failed. */
void mipsi_watchdog_install(void);
extern volatile unsigned long mipsi_wd_gen, mipsi_wd_fired;
#endif
