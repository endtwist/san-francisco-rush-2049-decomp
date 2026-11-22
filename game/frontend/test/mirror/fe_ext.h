/*
 * fe_ext — external-call ABI of the front-end ports.
 *
 * Every call a port makes to a function that is not ported natively goes through fe_ext(addr, args): the callee's ROM address plus the o32 argument registers as the MIPS
 * caller set them (a0-a3, f12/f14, stack arguments at sp+0x10 in the virtual stack). In the app fe_ext_handler is the platform's implementation of those services (text
 * draw to the UI command list, sound, 3D object placement); unimplemented ones are stubs that print once. In the test harness the same handler is installed for both sides and
 * every call is logged with the argument subset given by fe_sig.
 *
 * ROM: none (C helper)
 */
#ifndef FE_EXT_H
#define FE_EXT_H
#include "fe_ram.h"

typedef struct FeCall { u32 a[4]; f32 f12, f14; u32 sp; } FeCall;
typedef struct FeRet  { u32 v0; f32 f0; } FeRet;
typedef FeRet (*FeExtFn)(u32 addr, const FeCall *c);

extern FeExtFn fe_ext_handler;          /* NULL -> fe_ext_default */
FeRet fe_ext(u32 addr, const FeCall *c);
FeRet fe_ext_default(u32 addr, const FeCall *c);

/* signature: which argument registers a callee actually consumes (derived
 * from the callee's disassembly); used to compare call logs. */
typedef struct FeSig {
    u32 addr;
    const char *name;
    u8 amask;     /* bit i: a_i is an argument */
    u8 fmask;     /* bit0: f12, bit1: f14 */
    u8 nstack;    /* words at sp+0x10.. */
    u8 ret;       /* 0 void, 1 v0, 2 f0 */
} FeSig;
const FeSig *fe_sig(u32 addr);

/* convenience wrappers for ports */
static inline u32 fe_call4(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3)
{
    FeCall c; c.a[0] = a0; c.a[1] = a1; c.a[2] = a2; c.a[3] = a3;
    c.f12 = 0; c.f14 = 0; c.sp = fe_mem->sp;
    return fe_ext(addr, &c).v0;
}
static inline u32 fe_call0(u32 addr) { return fe_call4(addr, 0, 0, 0, 0); }
static inline u32 fe_call1(u32 addr, u32 a0) { return fe_call4(addr, a0, 0, 0, 0); }
static inline u32 fe_call2(u32 addr, u32 a0, u32 a1) { return fe_call4(addr, a0, a1, 0, 0); }
static inline u32 fe_call3(u32 addr, u32 a0, u32 a1, u32 a2) { return fe_call4(addr, a0, a1, a2, 0); }
/* float first arg (f12), ints follow in a1.. per o32 */
static inline FeRet fe_callf(u32 addr, f32 f12, f32 f14, u32 a1, u32 a2, u32 a3)
{
    FeCall c; c.a[0] = 0; c.a[1] = a1; c.a[2] = a2; c.a[3] = a3;
    c.f12 = f12; c.f14 = f14; c.sp = fe_mem->sp;
    return fe_ext(addr, &c);
}
/* store a stack argument (sp+0x10+4*i) of the current virtual frame */
static inline void fe_stackarg(u32 sp, int i, u32 v) { fe_w32(sp + 0x10 + 4 * (u32)i, v); }

#endif
