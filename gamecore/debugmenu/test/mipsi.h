/* VENDORED COPY (debugmenu workstream) of gamecore/frontend/test/mipsi.h — unmodified except include path. Validation oracle only. */
/* Minimal R4300 (o32 subset) interpreter used ONLY as a validation oracle:
 * it executes the ROM's own machine code (from an RDRAM dump) so ports can
 * be compared against it instruction-for-instruction in effect.
 * Not part of the shipped gamecore. FPU modelled as FR=0 (32 x 32-bit,
 * doubles in even/odd pairs, low word in the even register). */
#ifndef MIPSI_H
#define MIPSI_H
#include "fe_ram.h"

typedef struct Cpu {
    u32 r[32];
    u32 hi, lo;
    u32 pc;
    u32 f[32];
    u32 fcr31;
    long steps;
} Cpu;

#define MIPSI_RET_MAGIC 0xFFFFFFF0u
/* hook: called for each jal/jalr target (after the delay slot ran).
 * return 1 if handled (interpreter continues at ra), 0 to execute it. */
typedef int (*MipsiHook)(u32 target, Cpu *c, void *ud);

/* returns 0 ok, <0 error (message printed) */
/* optional per-instruction trace (coverage) */
extern void (*mipsi_trace)(u32 pc);
int mipsi_call(Cpu *c, u32 fn, MipsiHook hook, void *ud, long maxsteps);
f32 mipsi_getf(const Cpu *c, int r);
void mipsi_setf(Cpu *c, int r, f32 v);

#endif
