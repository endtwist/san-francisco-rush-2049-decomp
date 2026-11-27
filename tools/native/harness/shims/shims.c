/*
 * shims — handwritten shims and the shim table.
 *
 * The generated shims (gen/) are only listed here. The handwritten ones are 1:1 from the ROM
 * disassembly, because their C is not byte-matched (bzero, viUpdateTime, viGetTimeToDeadline),
 * because the matched C would spin on a thread primitive the host does not have (the message
 * queue trio), or because they are hardware access. They include bzero (0x80008590), bcopy
 * (0x8000D2B0), bcmp (0x8000F8D0), __isinf / __isnan (0x80002BF0 / 0x80002C60), sprintf
 * (0x80004990), __sinf / __cosf (0x80008730 / 0x800088F0, into game/physics), sqrtf (0x8000E3C0),
 * viUpdateTime (0x800013F4), viGetTimeToDeadline (0x80001578), osCreateMesgQueue (0x80006A00),
 * the message queue functions (0x800075E0, 0x80007440, osRecvMesg 0x80007270),
 * osVirtualToPhysical (0x8000D5C0), osPiStartDma (0x80008630) and __osSpGetStatus (0x8000D2A0).
 *
 * ROM: none (C helper)
 */
#include "runtime/shims/pp_shims.h"
#include "native/nat_lib.h"
#include "nat_nb.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
/* game/core: cache maintenance is a no-op on the host */
void osWritebackDCache(void *p, s32 len);

long pp_shim_calls, pp_shim_hw_calls, pp_shim_unported_calls;
void pp_shim_reset_counters(void) { pp_shim_calls = pp_shim_hw_calls = pp_shim_unported_calls = 0; }

/* once-per-key loud note (host policy / hardware-only paths) */
static void note_once(u32 key, const char *what)
{
    static u32 seen[512];
    static int nseen;
    for (int i = 0; i < nseen; i++) if (seen[i] == key) return;
    if (nseen < 512) seen[nseen++] = key;
    gc_stub_note(__FILE__, __LINE__, what);
}

/* ======================================================================
 * class 'a' — libc / libm
 * ==================================================================== */

/* bzero 0x80008590: pp_shim_bzero is in runtime/pp_rt.c (the overlay loaders and the mixer call it directly) */

/* bcopy 0x8000D2B0 (src, dst, n) -> dst: n == 0 or src == dst: nothing. The ROM copies
 * forward when dst < src or dst >= src + n (signed compares of the virtual addresses: `slt`, `add`), else backward
 * from the end; the forward copy uses byte / halfword / word blocks when src and dst share their alignment, which
 * never reads a byte it has already overwritten (dst < src), so every path leaves the bytes a byte-wise copy in the
 * same direction leaves. n < 0 makes the ROM's byte loop run until the address wraps (the game would crash): fault. */
u32 pp_shim_bcopy(u32 src, u32 dst, s32 n)
{
    u32 len = (u32)n;
    u8 *orig;
    if (n == 0 || src == dst) return dst;
    if (n < 0) pp_fault("bcopy: negative length (the ROM's byte loop runs off the end of memory)", 0x8000D2B0u);
    if (dst - src < len || src - dst < len) {       /* the ranges overlap: one buffer, so the copy sees its own writes */
        u32 lo = dst < src ? dst : src, hi = (dst < src ? src : dst) + len;
        u8 *span = nb_load(lo, hi - lo, &orig);
        nat_bcopy(span + (src - lo), span + (dst - lo), n);
        nb_store(lo, span, orig, hi - lo);
        nb_free(span);
    } else {
        u8 *dbuf = nb_load(dst, len, &orig);
        u8 *sbuf = nb_load(src, len, NULL);
        nat_bcopy(sbuf, dbuf, n);
        nb_store(dst, dbuf, orig, len);
        nb_free(dbuf);
        nb_free(sbuf);
    }
    free(orig);
    return dst;
}

/* bcmp 0x8000F8D0 (a, b, n): 0 when the first n bytes are equal (or n <= 0), else 1; the bytes are read a block at a time up to the first block that differs. */
s32 pp_shim_bcmp(u32 a, u32 b, s32 n)
{
    u32 done = 0;
    while (n > 0 && done < (u32)n) {
        u32 len = (u32)n - done < 4096u ? (u32)n - done : 4096u;
        u8 *pa = nb_load(a + done, len, NULL);
        u8 *pb = nb_load(b + done, len, NULL);
        s32 differ = nat_bcmp(pa, pb, (s32)len);
        nb_free(pa);
        nb_free(pb);
        if (differ) return 1;
        done += len;
    }
    return 0;
}

/* __isinf 0x80002BF0 / __isnan 0x80002C60: the ROM's bodies clear the
 * exponent of an all-ones-exponent double and compare with 0.0, so the
 * names are swapped relative to their meaning:
 *   __isinf(x) = 1 iff exp == 0x7FF and mantissa != 0   (NaN)
 *   __isnan(x) = 1 iff exp == 0x7FF and mantissa == 0   (+-Inf)
 * fcvt (gen/vsprintf.c) calls them exactly like that ("NaN" vs "Inf"). */
s32 pp_shim_isinf(f64 x) { return nat_dbl_is_nan(x); }
s32 pp_shim_isnan(f64 x) { return nat_dbl_is_inf(x); }

/* sprintf 0x80004990: spills a0..a3 to its arg area and calls
 * fcvt(buf, fmt, &arg2) — the ROM's BSD vsprintf (gen/vsprintf.c). Here the
 * caller's PPArgs are laid out as o32 argument slots in a shadow-stack frame
 * (above the 8 MB mirror, never compared), so fcvt walks them exactly as it
 * walks the ROM stack. */
PPRet pp_thunk_vsprintf(const PPArg *a);   /* gen/vsprintf.c: native pp_vsprintf behind its registry thunk (N64 addresses in, bytes copied) */
s32 pp_shim_sprintf(int n, const char *sig, const PPArg *args)
{
    PP_FRAME(fr, 8 * 40);
    int slot = 0;
    (void)sig;
    for (int i = 0; i < n && slot < 38; i++) {
        char k = args[i].k;
        if (k == 'd' || k == 'l') {
            u64 u;
            slot = (slot + 1) & ~1;
            if (k == 'd') memcpy(&u, &args[i].v.d, 8); else u = args[i].v.l;
            pp_st_u32(fr + 4 * slot, (u32)(u >> 32));
            pp_st_u32(fr + 4 * slot + 4, (u32)u);
            slot += 2;
        } else {
            u32 w;
            if (k == 'f') memcpy(&w, &args[i].v.f, 4); else w = args[i].v.i;
            pp_st_u32(fr + 4 * slot, w);
            slot++;
        }
    }
    if (n < 2) gc_fatal("sprintf shim: %d args", n);
    {
        PPArg va[3] = { pp_ai(pp_ld_u32(fr)), pp_ai(pp_ld_u32(fr + 4)), pp_ai(fr + 8) };
        return (s32)pp_thunk_vsprintf(va).i;
    }
}

/* libultra __sinf 0x80008730 / __cosf 0x800088F0 -> game/physics */
static PPRet t_sinf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = nat_sinf(a[0].v.f); return r; }
static PPRet t_cosf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = nat_cosf(a[0].v.f); return r; }
/* libm sqrtf 0x8000E3C0: the ROM body is `jr ra; sqrt.s f0, f12` (16 bytes incl. 2 nops), one
 * IEEE single-precision square root. Callers: s3d_emitter_calc (wave2/musyx override pp_call) and
 * inline jal sites in the game image. */
static PPRet t_sqrtf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = nat_sqrtf(a[0].v.f); return r; }

/* ======================================================================
 * class 'a' — scheduler / VI time (assembly of the ROM library, not byte-matched C)
 * ==================================================================== */

/* viUpdateTime 0x800013F4 */
void pp_shim_viUpdateTime(void)
{
    pp_st_s32(PPS_gViFrameDelta, pp_ld_s32(PPS_gViTickCounter) - pp_ld_s32(PPS_gViLastTick));
    pp_st_s32(PPS_gViLastTick, pp_ld_s32(PPS_gViTickCounter));
    if (pp_ld_s32(PPS_gScTimeEnabled) != 0) {
        pp_st_s32(PPS_gViAccumTotal, pp_ld_s32(PPS_gViAccumTotal) + pp_ld_s32(PPS_gViFrameDelta));
        pp_st_s32(PPS_gViAccumTime, pp_ld_s32(PPS_gViAccumTime) + pp_ld_s32(PPS_gViFrameDelta));
    } else {
        s32 d = pp_ld_s32(PPS_gViTickCounter) - pp_ld_s32(PPS_gViAccumTotal);
        pp_st_f32(PPS_osScElapsedTime, (f32)d * pp_ld_f32(PPS_gScaleSecondsPerTick));
    }
    if (!(pp_ld_s32(PPS_gViFrameDelta) < 6)) pp_st_s32(PPS_gViFrameDelta, 5);
    pp_st_f32(PPS_osScDeltaTime, (f32)pp_ld_s32(PPS_gViFrameDelta) * pp_ld_f32(PPS_gScaleSecondsPerTick));
}

/* viGetTimeToDeadline 0x80001578 */
f32 pp_shim_viGetTimeToDeadline(void)
{
    s32 d = pp_ld_s32(PPS_gViAccumTime) - pp_ld_s32(PPS_gViTickCounter);
    return (f32)d * pp_ld_f32(PPS_gScaleSecondsPerTick);
}

/* ======================================================================
 * class 'a' — message queues on the mirror (assembly of the ROM library)
 * ==================================================================== */
#define MQ_MTQ   0x00u
#define MQ_FULLQ 0x04u
#define MQ_VALID 0x08u
#define MQ_FIRST 0x0Cu
#define MQ_COUNT 0x10u
#define MQ_MSG   0x14u

/* osCreateMesgQueue 0x80006A00 */
void pp_shim_mq_create(u32 mq, u32 msgbuf, s32 count)
{
    pp_st_u32(mq + MQ_MTQ, PPS_osEmptyMesgQueue);
    pp_st_u32(mq + MQ_FULLQ, PPS_osEmptyMesgQueue);
    pp_st_s32(mq + MQ_VALID, 0);
    pp_st_s32(mq + MQ_FIRST, 0);
    pp_st_s32(mq + MQ_COUNT, count);
    pp_st_u32(mq + MQ_MSG, msgbuf);
}

/* a thread is parked on the queue's mtqueue/fullqueue list when the list
 * head's ->next is non-NULL; the ROM then pops it and osStartThread()s it
 * (a context switch). The host has no other thread: say so loudly. */
static void wake_waiter(u32 mq, u32 off, const char *op)
{
    u32 head = pp_ld_u32(mq + off);
    if (pp_ld_u32(head) != 0) {
        char why[200];
        snprintf(why, sizeof why, "%s: queue 0x%08X has a waiting thread (0x%08X); the ROM would "
                 "osStartThread it — host has no threads, waiter left parked", op, mq, head);
        note_once(mq ^ 0x5A5A0000u ^ off, why);
    }
}

static s32 block_policy(u32 mq, const char *op)
{
    char why[200];
    snprintf(why, sizeof why, "%s: OS_MESG_BLOCK on queue 0x%08X would block — no other thread can "
             "post on the host; returns -1 (core os_shim policy, references/boot-and-threads.md)", op, mq);
    note_once(mq, why);
    return -1;
}

/* 0x800075E0 (decomp "osJamMesg"): append at (first + validCount) % msgCount */
s32 pp_shim_mq_send(u32 mq, u32 msg, s32 flag)
{
    if (!(pp_ld_s32(mq + MQ_VALID) < pp_ld_s32(mq + MQ_COUNT))) {
        if (flag == 1) return block_policy(mq, "osSendMesg(0x800075E0)");
        return -1;
    }
    s32 idx = pp_rem_s32(pp_ld_s32(mq + MQ_FIRST) + pp_ld_s32(mq + MQ_VALID), pp_ld_s32(mq + MQ_COUNT));
    pp_st_u32(pp_ld_u32(mq + MQ_MSG) + (u32)idx * 4u, msg);
    pp_st_s32(mq + MQ_VALID, pp_ld_s32(mq + MQ_VALID) + 1);
    wake_waiter(mq, MQ_MTQ, "osSendMesg(0x800075E0)");
    return 0;
}

/* 0x80007440 (decomp "osSendMesg"): first = (first + msgCount - 1) % msgCount */
s32 pp_shim_mq_jam(u32 mq, u32 msg, s32 flag)
{
    if (!(pp_ld_s32(mq + MQ_VALID) < pp_ld_s32(mq + MQ_COUNT))) {
        if (flag == 1) return block_policy(mq, "osJamMesg(0x80007440)");
        return -1;
    }
    s32 cnt = pp_ld_s32(mq + MQ_COUNT);
    s32 first = pp_rem_s32(pp_ld_s32(mq + MQ_FIRST) + cnt - 1, cnt);
    pp_st_s32(mq + MQ_FIRST, first);
    pp_st_u32(pp_ld_u32(mq + MQ_MSG) + (u32)first * 4u, msg);
    pp_st_s32(mq + MQ_VALID, pp_ld_s32(mq + MQ_VALID) + 1);
    wake_waiter(mq, MQ_MTQ, "osJamMesg(0x80007440)");
    return 0;
}

/* osRecvMesg 0x80007270 */
s32 pp_shim_mq_recv(u32 mq, u32 msgp, s32 flag)
{
    if (pp_ld_s32(mq + MQ_VALID) == 0) {
        if (flag == 0) return -1;
        return block_policy(mq, "osRecvMesg(0x80007270)");
    }
    if (msgp != 0)
        pp_st_u32(msgp, pp_ld_u32(pp_ld_u32(mq + MQ_MSG) + (u32)pp_ld_s32(mq + MQ_FIRST) * 4u));
    pp_st_s32(mq + MQ_FIRST, pp_rem_s32(pp_ld_s32(mq + MQ_FIRST) + 1, pp_ld_s32(mq + MQ_COUNT)));
    pp_st_s32(mq + MQ_VALID, pp_ld_s32(mq + MQ_VALID) - 1);
    wake_waiter(mq, MQ_FULLQ, "osRecvMesg(0x80007270)");
    return 0;
}

s32 pp_shim_post_event(u32 e)
{
    u32 ent = PPS_osEventStateTab + e * 8u;
    u32 mq = pp_ld_u32(ent);
    if (mq == 0) return 1;
    return pp_shim_mq_send(mq, pp_ld_u32(ent + 4), 0);
}

/* osVirtualToPhysical 0x8000D5C0: KSEG0/KSEG1 -> & 0x1FFFFFFF; anything else
 * goes to __osTLBLookup (TLB hardware: none on the host -> loud, -1). */
u32 pp_shim_osVirtualToPhysical(u32 a)
{
    if (a >= 0x80000000u && a < 0xA0000000u) return a & 0x1FFFFFFFu;
    if (a >= 0xA0000000u && a < 0xC0000000u) return a & 0x1FFFFFFFu;
    note_once(0x8000D5C0u, "osVirtualToPhysical: KUSEG/KSEG2 address needs __osTLBLookup (TLB hardware) — "
              "hardware-only, returns -1");
    return 0xFFFFFFFFu;
}

/* ======================================================================
 * class 'b' — bound to game/core
 * ==================================================================== */

/* 0x80008630 (decomp "__osPiRawStartDma", really osPiStartDma(mb, pri,
 * direction, devAddr, vAddr, nbytes, mq)). N64-visible part with ROM
 * semantics: -1 if the PI manager is not running; else fill the OSIoMesg
 * (type 0xB read / 0xC write, pri, retQueue, dramAddr, devAddr, size,
 * piHandle = 0). The ROM then queues mb to the PI manager thread, which DMAs
 * and finally does osSendMesg(mb->retQueue, mb, NOBLOCK). Host binding: the
 * DMA runs synchronously through core (gc_pi_dma_to_rdram: mapped extracted
 * files, else the resources manifest by name; a development tool's
 * loaded ROM image only as a counted last resort; unresolved ranges abort loudly) and the
 * completion message is posted to retQueue immediately; the PI manager's
 * command queue is not touched (no PI thread). */
s32 pp_shim_osPiStartDma(u32 mb, s32 pri, s32 dir, u32 devAddr, u32 vAddr, u32 nbytes, u32 mq)
{
    if (pp_ld_u32(PPS_osPiMgrState) == 0) return -1;
    pp_st_u16(mb + 0, dir == 0 ? 0xB : 0xC);
    pp_st_u8(mb + 2, (u8)pri);
    pp_st_u32(mb + 4, mq);
    pp_st_u32(mb + 0xC, devAddr);
    pp_st_u32(mb + 8, vAddr);
    pp_st_u32(mb + 0x10, nbytes);
    pp_st_u32(mb + 0x14, 0);
    if (dir != 0) {
        note_once(0x80008630u, "osPiStartDma OS_WRITE (cartridge write) — hardware-only, not performed");
        return 0;
    }
    /* the cartridge byte the PI reads. The PI manager's DMA
     * routine (0x8000DDA0) writes PI_CART_ADDR = (handle base 0xB0000000 |
     * devAddr) & 0x1FFFFFFF (0x8000DF08..DF24); the cartridge domain starts at
     * physical 0x10000000, so ROM offset = devAddr & 0x0FFFFFFF for both forms
     * callers use (a ROM offset, or a KSEG1 cartridge address 0xB0xxxxxx as
     * the MusyX sample streamer passes). mb->devAddr above keeps the caller's
     * value, as the ROM's message does. */
    u32 rom = devAddr & 0x0FFFFFFFu;
    /* served from the resources folder by name (core gc_pi_read);
     * the access log names the caller (shims run inside the caller's port) */
    gc_cart_ctx(pp_cur_port && pp_cur_port->name ? pp_cur_port->name : "osPiStartDma(shim)");
    if (gc_pi_dma_to_rdram(rom, vAddr, nbytes) != 0)
        gc_fatal("osPiStartDma shim: cartridge 0x%06X..0x%06X (devAddr 0x%08X -> 0x%08X, %u bytes): not served by the "
                 "resources folder", rom, rom + nbytes, devAddr, vAddr, nbytes);
    pp_shim_mq_send(mq, mb, 0);
    return 0;
}

/* ======================================================================
 * thunks
 * ==================================================================== */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_bzero(const PPArg *a) { RET0; pp_shim_bzero(a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet t_bcopy(const PPArg *a) { RET0; r.i = pp_shim_bcopy(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_bcmp(const PPArg *a) { RET0; r.i = (u32)pp_shim_bcmp(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_isinf(const PPArg *a) { RET0; r.i = (u32)pp_shim_isinf(a[0].v.d); return r; }
static PPRet t_isnan(const PPArg *a) { RET0; r.i = (u32)pp_shim_isnan(a[0].v.d); return r; }
static PPRet t_viUpdateTime(const PPArg *a) { RET0; (void)a; pp_shim_viUpdateTime(); return r; }
static PPRet t_viGetTimeToDeadline(const PPArg *a) { RET0; (void)a; r.f = pp_shim_viGetTimeToDeadline(); return r; }
static PPRet t_mq_create(const PPArg *a) { RET0; pp_shim_mq_create(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_mq_send(const PPArg *a) { RET0; r.i = (u32)pp_shim_mq_send(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_mq_jam(const PPArg *a) { RET0; r.i = (u32)pp_shim_mq_jam(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_mq_recv(const PPArg *a) { RET0; r.i = (u32)pp_shim_mq_recv(a[0].v.i, a[1].v.i, (s32)a[2].v.i); return r; }
static PPRet t_v2p(const PPArg *a) { RET0; r.i = pp_shim_osVirtualToPhysical(a[0].v.i); return r; }
static PPRet t_pidma(const PPArg *a) { RET0; r.i = (u32)pp_shim_osPiStartDma(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i,
                                       a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i); return r; }
static PPRet t_wbdcache(const PPArg *a) { RET0; osWritebackDCache(NULL, (s32)a[1].v.i); return r; }
static PPRet v_sprintf(int n, const char *sig, const PPArg *a) { RET0; r.i = (u32)pp_shim_sprintf(n, sig, a); return r; }

/* class 'h': documented hardware-only no-ops. Return value = what the host
 * can honestly report; never silent. */
static PPRet hw(u32 addr, const char *why, u32 ret)
{
    RET0;
    note_once(addr, why);
    r.i = ret;
    return r;
}
static PPRet h_setglobalintmask(const PPArg *a) { (void)a; return hw(0x800071D0u,
    "osSetGlobalIntMask: COP0 Status / MI_INTR_MASK hardware — no-op, returns 0", 0); }
static PPRet h_disableint(const PPArg *a) { (void)a; return hw(0x8000C4B0u,
    "__osDisableInt: COP0 Status IE hardware — no-op, returns 0", 0); }
static PPRet h_restoreint(const PPArg *a) { (void)a; return hw(0x8000C520u,
    "__osRestoreInt: COP0 Status IE hardware — no-op", 0); }
static PPRet h_startthread(const PPArg *a) { (void)a; return hw(0x80007080u,
    "osStartThread: thread scheduling / context switch (eret) — host has no threads, the shell runs "
    "thread bodies; no-op", 0); }
static PPRet h_stopthread(const PPArg *a) { (void)a; return hw(0x8000BD90u,
    "0x8000BD90 (decomp \"osPfsChecker_full\", really osStopThread): thread scheduling — no-op", 0); }
static PPRet h_continit(const PPArg *a) { (void)a; return hw(0x80009450u,
    "0x80009450 (decomp \"__osContBuildPacket\", really osContInit): SI/PIF controller hardware — "
    "no-op, returns 0, bitpattern/status untouched; host input binds at game/input", 0); }
static PPRet h_motorinit(const PPArg *a) { (void)a; return hw(0x80009F20u,
    "osMotorInit: rumble pak over SI — hardware-only, returns PFS_ERR_NOPACK=1", 1); }
static PPRet h_motorstart(const PPArg *a) { (void)a; return hw(0x8000A194u,
    "osMotorStart/Stop: rumble pak over SI — hardware-only, returns PFS_ERR_NOPACK=1", 1); }
static PPRet h_pfsdelete(const PPArg *a) { (void)a; return hw(0x8000A520u,
    "osPfsDeleteFile: controller pak over SI — hardware-only, returns PFS_ERR_NOPACK=1", 1); }
/* 0x8000D2A0 (inventory name "bzero_alt"; really __osSpGetStatus: `lw v0, SP_STATUS_REG`, its only caller is
 * osSpTaskYielded, which the boot layer replaces, game/boot/boot_os.c): the host has no RSP status
 * register. It reports SP_STATUS_HALT (1): halted, never YIELDED (0x100) or TASKDONE (0x80), as the host's
 * osSpTaskYielded assumes (tasks complete atomically). Batch 14. */
static PPRet h_spgetstatus(const PPArg *a) { (void)a; return hw(0x8000D2A0u,
    "__osSpGetStatus (inventory bzero_alt): SP_STATUS_REG hardware — returns SP_STATUS_HALT=1", nat_sp_status()); }

#define INFO(var, nm, addr, sig, ret, fn, org) \
    static const PPPortInfo var = { nm, addr, sig, ret, 32, fn, org };
INFO(i_bzero,   "bzero",               0x80008590u, "ii",  'v', t_bzero, 's')
INFO(i_isinf,   "__isnan",             0x80002BF0u, "d",   'i', t_isinf, 's')
INFO(i_isnan,   "__isinf",             0x80002C60u, "d",   'i', t_isnan, 's')
INFO(i_sinf,    "sinf",                0x80008730u, "f",   'f', t_sinf, 's')
INFO(i_cosf,    "cosf",                0x800088F0u, "f",   'f', t_cosf, 's')
INFO(i_sqrtf,   "sqrtf",               0x8000E3C0u, "f",   'f', t_sqrtf, 's')
INFO(i_viut,    "viUpdateTime",        0x800013F4u, "",    'v', t_viUpdateTime, 's')
INFO(i_vigt,    "viGetTimeToDeadline", 0x80001578u, "",    'f', t_viGetTimeToDeadline, 's')
INFO(i_mqc,     "osCreateMesgQueue",   0x80006A00u, "iii", 'v', t_mq_create, 's')
INFO(i_mqr,     "osRecvMesg",          0x80007270u, "iii", 'i', t_mq_recv, 's')
INFO(i_mqj,     "osJamMesg",          0x80007440u, "iii", 'i', t_mq_jam, 's')
INFO(i_mqs,     "osSendMesg",           0x800075E0u, "iii", 'i', t_mq_send, 's')
INFO(i_v2p,     "osVirtualToPhysical", 0x8000D5C0u, "i",   'i', t_v2p, 's')
INFO(i_pidma,   "osPiStartDma",   0x80008630u, "iiiiiii", 'i', t_pidma, 'b')
INFO(i_wbd,     "osWritebackDCache",   0x80007CA0u, "ii",  'v', t_wbdcache, 'b')
INFO(i_sgim,    "osSetIntMask",  0x800071D0u, "i",   'i', h_setglobalintmask, 'w')
INFO(i_dis,     "__osDisableInt",      0x8000C4B0u, "",    'i', h_disableint, 'w')
INFO(i_res,     "__osRestoreInt",      0x8000C520u, "i",   'v', h_restoreint, 'w')
INFO(i_start,   "osStartThread",       0x80007080u, "i",   'v', h_startthread, 'w')
INFO(i_stop,    "osStopThread",   0x8000BD90u, "i",   'v', h_stopthread, 'w')
INFO(i_cinit,   "osContInit", 0x80009450u, "iii", 'i', h_continit, 'w')
INFO(i_minit,   "__osMotorAccess",         0x80009F20u, "ii",  'i', h_motorinit, 'w')
INFO(i_mstart,  "osMotorInit",        0x8000A194u, "iii", 'i', h_motorstart, 'w')
INFO(i_pfsdel,  "osPfsFileState",     0x8000A520u, "iii", 'i', h_pfsdelete, 'w')
INFO(i_spst,    "__osSpGetStatus",     0x8000D2A0u, "",    'i', h_spgetstatus, 'w')
INFO(i_bcopy,   "bcopy",               0x8000D2B0u, "iii", 'i', t_bcopy, 's')
INFO(i_bcmp,    "bcmp",                0x8000F8D0u, "iii", 'i', t_bcmp, 's')

/* generated (gen/NAME.c) */
extern const PPPortInfo pp_info_osScAddClient, pp_info_viDeadlinePassed, pp_info_update_viewport,
    pp_info_memchr, pp_info_memset, pp_info_modff, pp_info_vsprintf, pp_info_osSetEventMesg,
    pp_info_strlen, pp_info_memcpy, pp_info_guOrtho, pp_info_guPerspective, pp_info_guLookAtF,
    pp_info_guMtxF2L, pp_info_guMtxIdentF, pp_info_guMtxIdent, pp_info_osGetThreadId,
    pp_info_modf, pp_info___ecvt_internal, pp_info___round_helper;   /* fcvt's libm helpers (gen/vsprintf.c) */

/* sorted by address */
const PPShim pp_shim_table[] = {
    { 0x800005D4u, "osScAddClient",       NULL,                                   'a', &pp_info_osScAddClient, NULL },
    { 0x800013F4u, "viUpdateTime",        NULL,                                   'a', &i_viut, NULL },
    { 0x80001578u, "viGetTimeToDeadline", NULL,                                   'a', &i_vigt, NULL },
    { 0x800015BCu, "viDeadlinePassed",    NULL,                                   'a', &pp_info_viDeadlinePassed, NULL },
    { 0x80001F2Cu, "update_viewport",     "viewport offset + display_update (OSViMode on the mirror)", 'a', &pp_info_update_viewport, NULL },
    { 0x80002730u, "memchr",              NULL,                                   'a', &pp_info_memchr, NULL },
    { 0x80002790u, "memset",              NULL,                                   'a', &pp_info_memset, NULL },
    { 0x800028A0u, "modf",                "libm modf (fcvt's callee)",           'a', &pp_info_modf, NULL },
    { 0x80002A64u, "modff",               NULL,                                   'a', &pp_info_modff, NULL },
    { 0x80002BF0u, "__isinf",             "1 iff NaN (name swapped in the ROM)",  'a', &i_isinf, NULL },
    { 0x80002C60u, "__isnan",             "1 iff +-Inf (name swapped in the ROM)",'a', &i_isnan, NULL },
    { 0x80002CD0u, "fcvt",                "BSD vsprintf(buf, fmt, ap)",           'a', &pp_info_vsprintf, NULL },
    { 0x80003C3Cu, "__ecvt_internal",     "BSD cvt() (fcvt's callee)",           'a', &pp_info___ecvt_internal, NULL },
    { 0x80004674u, "__round_helper",      "BSD round() (fcvt's callee)",         'a', &pp_info___round_helper, NULL },
    { 0x80004990u, "sprintf",             NULL,                                   'a', NULL, v_sprintf },
    { 0x80006A00u, "osCreateMesgQueue",   NULL,                                   'a', &i_mqc, NULL },
    { 0x80006E10u, "osSetEventMesgAlt",   "osSetEventMesg",                       'a', &pp_info_osSetEventMesg, NULL },
    { 0x80007080u, "osStartThread",       NULL,                                   'h', &i_start, NULL },
    { 0x800071D0u, "osSetIntMask",  NULL,                                   'h', &i_sgim, NULL },
    { 0x80007270u, "osRecvMesg",          NULL,                                   'a', &i_mqr, NULL },
    { 0x80007440u, "osSendMesg",          "osJamMesg (insert at head)",           'a', &i_mqj, NULL },
    { 0x800075E0u, "osJamMesg",           "osSendMesg (append at tail)",          'a', &i_mqs, NULL },
    { 0x80007C40u, "strlen",              NULL,                                   'a', &pp_info_strlen, NULL },
    { 0x80007C68u, "memcpy",              NULL,                                   'a', &pp_info_memcpy, NULL },
    { 0x80007CA0u, "osWritebackDCache",   NULL,                                   'b', &i_wbd, NULL },
    { 0x80008590u, "bzero",               NULL,                                   'a', &i_bzero, NULL },
    { 0x80008630u, "__osPiRawStartDma",   "osPiStartDma",                         'b', &i_pidma, NULL },
    { 0x80008730u, "sinf",                "libultra __sinf",                      'a', &i_sinf, NULL },
    { 0x800088F0u, "cosf",                "libultra __cosf",                      'a', &i_cosf, NULL },
    { 0x80008BB4u, "guOrtho",             NULL,                                   'a', &pp_info_guOrtho, NULL },
    { 0x80008E50u, "guPerspective",       NULL,                                   'a', &pp_info_guPerspective, NULL },
    { 0x80008EB0u, "guLookAtF",           NULL,                                   'a', &pp_info_guLookAtF, NULL },
    { 0x800091E0u, "guMtxF2L",            NULL,                                   'a', &pp_info_guMtxF2L, NULL },
    { 0x80009394u, "guMtxIdentF",         NULL,                                   'a', &pp_info_guMtxIdentF, NULL },
    { 0x8000941Cu, "guMtxIdent",          NULL,                                   'a', &pp_info_guMtxIdent, NULL },
    { 0x80009450u, "__osContBuildPacket", "osContInit",                           'h', &i_cinit, NULL },
    { 0x80009F20u, "__osMotorAccess",         NULL,                                   'h', &i_minit, NULL },
    { 0x8000A194u, "osMotorInit",        NULL,                                   'h', &i_mstart, NULL },
    { 0x8000A520u, "osPfsFileState",     NULL,                                   'h', &i_pfsdel, NULL },
    { 0x8000BD90u, "osPfsChecker_full",   "osStopThread",                         'h', &i_stop, NULL },
    { 0x8000BE50u, "osPfsReAllocate",     "osGetThreadId",                       'a', &pp_info_osGetThreadId, NULL },
    { 0x8000C4B0u, "__osDisableInt",      NULL,                                   'h', &i_dis, NULL },
    { 0x8000C520u, "__osRestoreInt",      NULL,                                   'h', &i_res, NULL },
    { 0x8000D2A0u, "__osSpGetStatus",     "inventory bzero_alt; SP_STATUS_HALT",  'h', &i_spst, NULL },
    { 0x8000D2B0u, "bcopy",               "memmove-equivalent, returns dst",      'a', &i_bcopy, NULL },
    { 0x8000D5C0u, "osVirtualToPhysical", NULL,                                   'a', &i_v2p, NULL },
    { 0x8000E3C0u, "sqrtf",               "libm sqrt.s",                          'a', &i_sqrtf, NULL },
    { 0x8000F8D0u, "bcmp",                "0 equal / 1 differ",                   'a', &i_bcmp, NULL },
};
const int pp_shim_count = sizeof pp_shim_table / sizeof pp_shim_table[0];

const PPShim *pp_shim_lookup(u32 addr)
{
    int lo = 0, hi = pp_shim_count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (pp_shim_table[m].addr == addr) return &pp_shim_table[m];
        if (pp_shim_table[m].addr < addr) lo = m + 1; else hi = m - 1;
    }
    return NULL;
}

const PPShim *pp_shim_lookup_name(const char *name)
{
    for (int i = 0; i < pp_shim_count; i++)
        if (!strcmp(pp_shim_table[i].name, name)) return &pp_shim_table[i];
    return NULL;
}

PPRet pp_shim_invoke(const PPShim *s, int n, const char *sig, const PPArg *args)
{
    pp_shim_calls++;
    if (s->klass == 'h') pp_shim_hw_calls++;
    if (s->vfn) return s->vfn(n, sig, args);
    return s->info->fn(args);
}
