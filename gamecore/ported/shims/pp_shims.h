/* gamecore/ported/shims/pp_shims.h — host shims for the static-image callees
 * (libc / libm / libultra / scheduler) of the ported library (docs/060).
 *
 * Every entry is keyed by the callee's ROM address, exactly like the port
 * registry, and is reached from generated code through pp_call() ->
 * registry miss -> pp_unported_call() (production: shims/pp_shim_fallback.c)
 * -> pp_shim_lookup(). Classes:
 *   'a'  N64-exact shim on the RDRAM mirror (generated from byte-matched C by
 *        gen_shims.py, or handwritten from the disassembly); validated
 *        against the ROM routine in mipsi by shim_oracle.c
 *   'b'  bound to a gamecore/core host service (PI DMA from extracted files,
 *        cache no-ops); the N64-visible part (descriptor fields, completion
 *        message) is on the mirror with ROM semantics
 *   'h'  hardware-only: documented loud no-op (COP0/MI interrupt masks, SI
 *        controller/pak, thread context switch). Never silent: the first call
 *        per address prints a "STUB: ... hardware-only" line and is counted.
 * An address that is not in the table stays a LOUD unported stub
 * (rt/pp_fallback_stub.c) — counted in pp_shim_unported_calls. */
#ifndef PP_SHIMS_H
#define PP_SHIMS_H
#include "pp_rt.h"

typedef PPRet (*pp_shim_vfn)(int n, const char *sig, const PPArg *args);
typedef struct {
    u32 addr;
    const char *name;        /* name in the ROM symbol file */
    const char *identity;    /* what the ROM code really is (when the decomp name is wrong) */
    char klass;              /* 'a' exact, 'b' bound, 'h' hardware-only */
    const PPPortInfo *info;  /* fixed-arity entry (PPArg thunk), or NULL ... */
    pp_shim_vfn vfn;         /* ... variadic entry (needs n + sig: sprintf) */
} PPShim;

extern const PPShim pp_shim_table[];   /* sorted by addr */
extern const int pp_shim_count;
const PPShim *pp_shim_lookup(u32 addr);
const PPShim *pp_shim_lookup_name(const char *name);
PPRet pp_shim_invoke(const PPShim *s, int n, const char *sig, const PPArg *args);

/* counters (production fallback + tests) */
extern long pp_shim_calls;          /* every call that reached a shim     */
extern long pp_shim_hw_calls;       /* ... of which class 'h'             */
extern long pp_shim_unported_calls; /* calls that fell through to the loud stub */
void pp_shim_reset_counters(void);
/* production fallback only: distinct addresses that fell through to the loud
 * stub so far (returns the total; copies up to max) */
int pp_shim_unported_list(u32 *out, int max);

/* N64 OSMesgQueue on the mirror (+0 mtqueue, +4 fullqueue, +8 validCount,
 * +0xC first, +0x10 msgCount, +0x14 msg[]). ROM semantics of
 *   0x800075E0 (decomp "osJamMesg", really osSendMesg: append at tail),
 *   0x80007440 (decomp "osSendMesg", really osJamMesg: insert at head),
 *   0x80007270 osRecvMesg.
 * Host policy for OS_MESG_BLOCK on a full/empty queue (single-threaded, as
 * gamecore/core/os_shim.c): returns -1 and says so once per queue address. */
s32 pp_shim_mq_send(u32 mq, u32 msg, s32 flag);
s32 pp_shim_mq_jam(u32 mq, u32 msg, s32 flag);
s32 pp_shim_mq_recv(u32 mq, u32 msgp, s32 flag);
void pp_shim_mq_create(u32 mq, u32 msgbuf, s32 count);

/* Host-shell adapter: deliver libultra event `e` (OS_EVENT_*) the way the
 * N64 exception handler does: send __osEventStateTab[e].msg to
 * __osEventStateTab[e].queue (registered by osSetEventMesg, 0x80006E10),
 * non-blocking. Returns the send result, or 1 if no queue is registered. */
s32 pp_shim_post_event(u32 e);

/* ROM data addresses the handwritten shims use (from the ROM's own
 * lui/addiu pairs; shim_oracle.c re-derives each from the instruction words
 * of a real dump and fails if any differs). */
#define PPS_osEmptyMesgQueue   0x8002C3D0u
#define PPS_osRunningThread    0x8002C3E0u
#define PPS_osEventStateTab    0x80036710u
#define PPS_osPiMgrState       0x8002C380u
#define PPS_gViTickCounter     0x8002EB64u
#define PPS_gViLastTick        0x8002EBA4u
#define PPS_gViFrameDelta      0x8002EB98u
#define PPS_gScTimeEnabled     0x8002AFB0u
#define PPS_gViAccumTotal      0x8002EBA0u
#define PPS_gViAccumTime       0x8002EB9Cu
#define PPS_gScaleSecondsPerTick 0x8002AFB8u
#define PPS_osScElapsedTime    0x8002EB90u
#define PPS_osScDeltaTime      0x8002EB94u

/* handwritten 'a' shims, callable directly */
void pp_shim_bzero(u32 p, s32 n);
u32  pp_shim_bcopy(u32 src, u32 dst, s32 n);   /* ROM 0x8000D2B0, returns dst (batch 14, docs/105) */
s32  pp_shim_bcmp(u32 a, u32 b, s32 n);        /* ROM 0x8000F8D0: 0 equal, 1 differ */
s32  pp_shim_isinf(f64 x);   /* ROM 0x80002BF0: 1 iff exponent all-ones AND mantissa != 0 */
s32  pp_shim_isnan(f64 x);   /* ROM 0x80002C60: 1 iff exponent all-ones AND mantissa == 0 */
void pp_shim_viUpdateTime(void);
f32  pp_shim_viGetTimeToDeadline(void);
u32  pp_shim_osVirtualToPhysical(u32 a);
s32  pp_shim_sprintf(int n, const char *sig, const PPArg *args);
s32  pp_shim_osPiStartDma(u32 mb, s32 pri, s32 dir, u32 devAddr, u32 vAddr, u32 nbytes, u32 mq);
#endif
