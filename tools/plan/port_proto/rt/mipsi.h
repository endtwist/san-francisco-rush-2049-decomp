/* mipsi — minimal R4300 (MIPS III) user-mode interpreter used ONLY as a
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

extern uint8_t *mipsi_mem;                 /* MIPSI_MEM_SIZE bytes, big-endian */
/* lowest / highest+1 physical RDRAM byte written (< MIPSI_RAM_SIZE only);
 * reset by the caller. */
extern uint32_t mipsi_wlo, mipsi_whi;
/* optional per-byte write map (MIPSI_MEM_SIZE bytes, caller-owned/cleared) */
extern uint8_t *mipsi_wmap;

void mipsi_init(MipsCpu *cpu);
void mipsi_set_hook(uint32_t addr, mipsi_hook_fn fn, void *user);
void mipsi_clear_hooks(void);
void mipsi_set_call_observer(mipsi_call_fn fn, void *user);

/* Run function `addr` with integer args a0..a3 (+ optional stack args /
 * float args set by the caller beforehand) until it returns. Returns 0 on a
 * clean return, -1 on fault or instruction budget exhaustion. */
int mipsi_call(MipsCpu *cpu, uint32_t addr, uint64_t budget);

uint32_t mipsi_phys(uint32_t vaddr, int *ok);
#endif
