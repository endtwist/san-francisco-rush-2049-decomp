/*
 * mipsi — R4300 (MIPS III) user-mode interpreter, used only as a validation oracle.
 *
 * Runs the original ROM machine code resident in an RDRAM dump on the same flat big-endian
 * memory the C side uses. Besides the interpreter it tracks the RDRAM range written, offers
 * optional data read and write observers (mipsi_rd_hook / mipsi_wr_hook), counts KSEG1
 * accesses (mipsi_mmio_n), and records ROM-side coverage (mipsi_cov*: per-instruction executed,
 * branch-taken and branch-not-taken bits for one PC range). All of that is off by default.
 * Never linked into the production build.
 *
 * ROM: none (C helper)
 */
#include "mipsi.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
#define fd_set mipsi_sys_fd_set      /* the interpreter has its own fd_set() */
#include <signal.h>
#include <sys/time.h>
#undef fd_set

uint8_t *mipsi_mem;
uint8_t *mipsi_cov;                  /* ROM coverage bits (see mipsi.h), NULL = off */
uint32_t mipsi_cov_lo, mipsi_cov_n;
uint32_t mipsi_wlo = 0xFFFFFFFFu, mipsi_whi = 0;
static void wtrack(uint32_t p, uint32_t n)
{
    if (p >= MIPSI_RAM_SIZE) return;
    if (p < mipsi_wlo) mipsi_wlo = p;
    if (p + n > mipsi_whi) mipsi_whi = p + n;
}

#define MAX_HOOKS 512
static struct { uint32_t addr; mipsi_hook_fn fn; void *user; } g_hooks[MAX_HOOKS];
static int g_nhooks;
uint32_t g_pctrace_lo, g_pctrace_hi;
static mipsi_call_fn g_obs;
static void *g_obs_user;

void mipsi_set_hook(uint32_t addr, mipsi_hook_fn fn, void *user)
{
    for (int i = 0; i < g_nhooks; i++)
        if (g_hooks[i].addr == addr) { g_hooks[i].fn = fn; g_hooks[i].user = user; return; }
    if (g_nhooks < MAX_HOOKS) {
        g_hooks[g_nhooks].addr = addr; g_hooks[g_nhooks].fn = fn; g_hooks[g_nhooks].user = user;
        g_nhooks++;
    }
}
void mipsi_clear_hooks(void) { g_nhooks = 0; }
void mipsi_del_hook(uint32_t addr)
{
    for (int i = 0; i < g_nhooks; i++)
        if (g_hooks[i].addr == addr) { g_hooks[i] = g_hooks[--g_nhooks]; return; }
}
void mipsi_set_call_observer(mipsi_call_fn fn, void *user) { g_obs = fn; g_obs_user = user; }

void mipsi_init(MipsCpu *cpu)
{
    memset(cpu, 0, sizeof *cpu);
    cpu->r[29] = (uint64_t)(int64_t)(int32_t)MIPSI_STACK_TOP;
    cpu->fcr31 = 0x01000000; /* FS set as on the N64 boot path; RM=nearest */
}

uint32_t mipsi_phys(uint32_t v, int *ok)
{
    uint32_t p;
    if (v >= 0x80000000u && v < 0xC0000000u) p = v & 0x1FFFFFFFu;
    else { *ok = 0; return 0; }
    *ok = p < MIPSI_MEM_SIZE;
    return p;
}

static void fault(MipsCpu *c, const char *fmt, uint32_t a, uint32_t b)
{
    if (!c->fault) {
        c->fault = 1;
        snprintf(c->fault_msg, sizeof c->fault_msg, fmt, a, b);
    }
}

unsigned long mipsi_mmio_n;   /* KSEG1 (MMIO) accesses, counted for oracle2 -S */
static int addr_ok(MipsCpu *c, uint32_t v, uint32_t *p)
{
    int ok;
    *p = mipsi_phys(v, &ok);
    if (!ok) {
        if (v >= 0xA0000000u && v < 0xC0000000u) { mipsi_mmio_n++; return 0; } /* MMIO: silent (counted) */
        fault(c, "bad address 0x%08X at pc 0x%08X", v, c->pc);
        return 0;
    }
    return 1;
}

void (*mipsi_rd_hook)(uint32_t phys, int sz, int fp);
static int g_fpld;
#define RDH(p, n) do { if (mipsi_rd_hook) mipsi_rd_hook((p), (n), g_fpld); } while (0)
static uint32_t rd8(MipsCpu *c, uint32_t a) { uint32_t p; if (!addr_ok(c, a, &p)) return 0; RDH(p, 1); return mipsi_mem[p]; }
/* R4300: lh/lhu/lw/lwc1/sh/sw/swc1 (and ld/sd/ldc1/sdc1 not 8-byte aligned)
 * at a misaligned address raise Address
 * Error; such a state is not one the game survives -> REF fault (INVALID), not
 * a silently-working access the C port would then be compared against
 *. lwl/lwr/swl/swr call rd32/wr32 with the aligned word. */
#define MISALIGNED(c, a, m) ((a) & (m) ? (fault((c), "address error (misaligned 0x%08X) at pc 0x%08X", (a), (c)->pc), 1) : 0)
static uint32_t rd16(MipsCpu *c, uint32_t a)
{
    uint32_t p; if (MISALIGNED(c, a, 1) || !addr_ok(c, a, &p)) return 0;
    RDH(p, 2);
    return (uint32_t)mipsi_mem[p] << 8 | mipsi_mem[p + 1];
}
static uint32_t rd32f(MipsCpu *c, uint32_t a)
{
    uint32_t p; if (!addr_ok(c, a, &p)) return 0;
    return (uint32_t)mipsi_mem[p] << 24 | (uint32_t)mipsi_mem[p + 1] << 16 |
           (uint32_t)mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3];
}
static uint32_t rd32(MipsCpu *c, uint32_t a)
{
    uint32_t p; if (MISALIGNED(c, a, 3) || !addr_ok(c, a, &p)) return 0;
    RDH(p, 4);
    return (uint32_t)mipsi_mem[p] << 24 | (uint32_t)mipsi_mem[p + 1] << 16 |
           (uint32_t)mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3];
}
void (*mipsi_wr_hook)(uint32_t phys, int sz);
/* KSEG1 (MMIO) store observer: virtual address, width, value; NULL = off */
void (*mipsi_mmio_wr_hook)(uint32_t vaddr, int sz, uint32_t v);
#define MMIOW(a, n, v) do { if (mipsi_mmio_wr_hook && (a) >= 0xA0000000u && (a) < 0xC0000000u) mipsi_mmio_wr_hook((a), (n), (v)); } while (0)
static void wr8(MipsCpu *c, uint32_t a, uint32_t v)
{
    uint32_t p; if (!addr_ok(c, a, &p)) { c->mmio_writes++; MMIOW(a, 1, v); return; }
    if (mipsi_wr_hook) mipsi_wr_hook(p, 1);
    wtrack(p, 1);
    mipsi_mem[p] = (uint8_t)v;
}
static void wr16(MipsCpu *c, uint32_t a, uint32_t v)
{
    uint32_t p; if (MISALIGNED(c, a, 1)) return;
    if (!addr_ok(c, a, &p)) { c->mmio_writes++; MMIOW(a, 2, v); return; }
    if (mipsi_wr_hook) mipsi_wr_hook(p, 2);
    wtrack(p, 2);
    mipsi_mem[p] = (uint8_t)(v >> 8); mipsi_mem[p + 1] = (uint8_t)v;
}
static void wr32(MipsCpu *c, uint32_t a, uint32_t v)
{
    uint32_t p; if (MISALIGNED(c, a, 3)) return;
    if (!addr_ok(c, a, &p)) { c->mmio_writes++; MMIOW(a, 4, v); return; }
    if (mipsi_wr_hook) mipsi_wr_hook(p, 4);
    wtrack(p, 4);
    mipsi_mem[p] = (uint8_t)(v >> 24); mipsi_mem[p + 1] = (uint8_t)(v >> 16);
    mipsi_mem[p + 2] = (uint8_t)(v >> 8); mipsi_mem[p + 3] = (uint8_t)v;
}

#define SX32(x) ((uint64_t)(int64_t)(int32_t)(uint32_t)(x))
#define SX16(x) ((int32_t)(int16_t)(uint16_t)(x))

static float  fs_get(MipsCpu *c, int r) { float f; memcpy(&f, &c->f[r], 4); return f; }
static void   fs_set(MipsCpu *c, int r, float v) { memcpy(&c->f[r], &v, 4); }
static double fd_get(MipsCpu *c, int r)
{
    uint64_t u = (uint64_t)c->f[(r & ~1) + 1] << 32 | c->f[r & ~1];
    double d; memcpy(&d, &u, 8); return d;
}
static void fd_set(MipsCpu *c, int r, double v)
{
    uint64_t u; memcpy(&u, &v, 8);
    c->f[r & ~1] = (uint32_t)u; c->f[(r & ~1) + 1] = (uint32_t)(u >> 32);
}

static int32_t round_mode(MipsCpu *c, double v, int mode)
{
    double r;
    switch (mode) {
    case 0: r = nearbyint(v); break;   /* host default: round-to-nearest-even */
    case 1: r = trunc(v); break;
    case 2: r = ceil(v); break;
    default: r = floor(v); break;
    }
    /* out of range / NaN / infinity: the R4300 does NOT deliver the IEEE
     * Invalid result. Its FPU cannot represent the conversion and raises the
     * unmaskable Unimplemented Operation exception (FCSR cause E, bit 17) for
     * cvt.w / round.w / trunc.w / ceil.w / floor.w. libultra's __osException
     * (ROM 0x8000CB64..) dispatches only Int / Break / CpU; every other cause,
     * FPE included, takes the panic path at 0x8000CEAC: the thread is STOPPED
     * with OS_FLAG_FAULT and OS_EVENT_FAULT is posted, i.e. the game thread
     * dies. IDO's float->unsigned sequence (cfc1; andi 0x78; retry on v-2^31,
     * ROM e.g. 0x800F5DF0) assumes IRIX, whose kernel emulates the trapped
     * conversion and sets the V flag; on the N64 that arm is never reached
     * alive. So such a state is not one the game survives: REF faults
     * (INVALID, no evidence), as for misaligned accesses.
     * The C side does the same (pp_f2i_* in pp_rt.h fault). */
    if (!(r >= -2147483648.0 && r <= 2147483647.0)) {
        c->fcr31 |= 0x00020000u;
        fault(c, "FPE: unimplemented operation (float->int conversion out of range / NaN) at pc 0x%08X, fcr31 0x%08X", c->pc, c->fcr31);
        return 0;
    }
    return (int32_t)r;
}

static int fcompare(double a, double b, int cond)
{
    int un = isnan(a) || isnan(b);
    int eq = !un && a == b;
    int lt = !un && a < b;
    int res = 0;
    if ((cond & 1) && un) res = 1;
    if ((cond & 2) && eq) res = 1;
    if ((cond & 4) && lt) res = 1;
    return res;
}

/* Executes one instruction at c->pc. Returns branch target info via *npc. */
static void step(MipsCpu *c, uint32_t *npc_p, int *in_delay, uint32_t *delay_target, int *skip_next)
{
    uint32_t pc = c->pc;
    uint32_t ins = rd32f(c, pc);
    uint32_t op = ins >> 26, rs = (ins >> 21) & 31, rt = (ins >> 16) & 31, rd = (ins >> 11) & 31;
    uint32_t sa = (ins >> 6) & 31, fn = ins & 63;
    int32_t simm = SX16(ins & 0xFFFF);
    uint32_t uimm = ins & 0xFFFF;
    uint64_t *R = c->r;
    uint32_t npc = pc + 4;
    int branch = 0, taken = 0, likely = 0, link = 0;
    uint32_t target = 0;
    c->icount++;

#define RS32 ((uint32_t)R[rs])
#define RT32 ((uint32_t)R[rt])
#define SETR(n, v) do { if ((n) != 0) R[(n)] = (v); } while (0)

    switch (op) {
    case 0x00: /* SPECIAL */
        switch (fn) {
        case 0x00: SETR(rd, SX32(RT32 << sa)); break;                       /* sll */
        case 0x02: SETR(rd, SX32(RT32 >> sa)); break;                       /* srl */
        case 0x03: SETR(rd, SX32((int32_t)RT32 >> sa)); break;              /* sra */
        case 0x04: SETR(rd, SX32(RT32 << (RS32 & 31))); break;              /* sllv */
        case 0x06: SETR(rd, SX32(RT32 >> (RS32 & 31))); break;              /* srlv */
        case 0x07: SETR(rd, SX32((int32_t)RT32 >> (RS32 & 31))); break;     /* srav */
        case 0x08: branch = 1; taken = 1; target = RS32; break;            /* jr */
        case 0x09: branch = 1; taken = 1; target = RS32; link = 1; break;  /* jalr */
        case 0x0F: break;                                                   /* sync */
        case 0x10: SETR(rd, c->hi); break;
        case 0x11: c->hi = R[rs]; break;
        case 0x12: SETR(rd, c->lo); break;
        case 0x13: c->lo = R[rs]; break;
        case 0x14: SETR(rd, R[rt] << (RS32 & 63)); break;                   /* dsllv */
        case 0x16: SETR(rd, R[rt] >> (RS32 & 63)); break;                   /* dsrlv */
        case 0x17: SETR(rd, (uint64_t)((int64_t)R[rt] >> (RS32 & 63))); break;
        case 0x18: { int64_t p = (int32_t)RS32 * (int64_t)(int32_t)RT32;
                     c->lo = SX32((uint32_t)p); c->hi = SX32((uint32_t)((uint64_t)p >> 32)); } break;
        case 0x19: { uint64_t p = (uint64_t)RS32 * (uint64_t)RT32;
                     c->lo = SX32((uint32_t)p); c->hi = SX32((uint32_t)(p >> 32)); } break;
        case 0x1A: { int32_t a = (int32_t)RS32, b = (int32_t)RT32;
                     if (b == 0) { c->lo = SX32(a < 0 ? 1 : 0xFFFFFFFF); c->hi = SX32(a); }
                     else if (a == INT32_MIN && b == -1) { c->lo = SX32(a); c->hi = 0; }
                     else { c->lo = SX32(a / b); c->hi = SX32(a % b); } } break;
        case 0x1B: { uint32_t a = RS32, b = RT32;
                     if (b == 0) { c->lo = SX32(0xFFFFFFFF); c->hi = SX32(a); }
                     else { c->lo = SX32(a / b); c->hi = SX32(a % b); } } break;
        case 0x1C: { __int128 p = (__int128)(int64_t)R[rs] * (int64_t)R[rt];
                     c->lo = (uint64_t)p; c->hi = (uint64_t)(p >> 64); } break; /* dmult */
        case 0x1D: { unsigned __int128 p = (unsigned __int128)R[rs] * R[rt];
                     c->lo = (uint64_t)p; c->hi = (uint64_t)(p >> 64); } break;
        case 0x1E: { int64_t a = (int64_t)R[rs], b = (int64_t)R[rt];
                     if (b) { c->lo = (uint64_t)(a / b); c->hi = (uint64_t)(a % b); } } break;
        case 0x1F: { uint64_t a = R[rs], b = R[rt];
                     if (b) { c->lo = a / b; c->hi = a % b; } } break;
        case 0x20: case 0x21: SETR(rd, SX32(RS32 + RT32)); break;           /* add(u) */
        case 0x22: case 0x23: SETR(rd, SX32(RS32 - RT32)); break;           /* sub(u) */
        case 0x24: SETR(rd, R[rs] & R[rt]); break;
        case 0x25: SETR(rd, R[rs] | R[rt]); break;
        case 0x26: SETR(rd, R[rs] ^ R[rt]); break;
        case 0x27: SETR(rd, ~(R[rs] | R[rt])); break;
        case 0x2A: SETR(rd, (int64_t)R[rs] < (int64_t)R[rt]); break;
        case 0x2B: SETR(rd, R[rs] < R[rt]); break;
        case 0x2C: case 0x2D: SETR(rd, R[rs] + R[rt]); break;              /* dadd(u) */
        case 0x2E: case 0x2F: SETR(rd, R[rs] - R[rt]); break;
        case 0x34: if (R[rs] == R[rt]) fault(c, "teq trap at 0x%08X%c", pc, ' '); break;
        case 0x38: SETR(rd, R[rt] << sa); break;                            /* dsll */
        case 0x3A: SETR(rd, R[rt] >> sa); break;
        case 0x3B: SETR(rd, (uint64_t)((int64_t)R[rt] >> sa)); break;
        case 0x3C: SETR(rd, R[rt] << (sa + 32)); break;
        case 0x3E: SETR(rd, R[rt] >> (sa + 32)); break;
        case 0x3F: SETR(rd, (uint64_t)((int64_t)R[rt] >> (sa + 32))); break;
        case 0x0D: fault(c, "break at 0x%08X%c", pc, ' '); break;
        default: fault(c, "unimpl SPECIAL fn 0x%02X at 0x%08X", fn, pc);
        }
        break;
    case 0x01: /* REGIMM */
        branch = 1; target = pc + 4 + ((uint32_t)simm << 2);
        switch (rt) {
        case 0x00: taken = (int64_t)R[rs] < 0; break;
        case 0x01: taken = (int64_t)R[rs] >= 0; break;
        case 0x02: taken = (int64_t)R[rs] < 0; likely = 1; break;
        case 0x03: taken = (int64_t)R[rs] >= 0; likely = 1; break;
        case 0x10: taken = (int64_t)R[rs] < 0; link = 1; break;
        case 0x11: taken = (int64_t)R[rs] >= 0; link = 1; break;
        default: branch = 0; fault(c, "unimpl REGIMM 0x%02X at 0x%08X", rt, pc);
        }
        break;
    case 0x02: branch = 1; taken = 1; target = (pc & 0xF0000000u) | ((ins & 0x3FFFFFF) << 2); break;
    case 0x03: branch = 1; taken = 1; link = 1; target = (pc & 0xF0000000u) | ((ins & 0x3FFFFFF) << 2); break;
    case 0x04: case 0x14: branch = 1; taken = R[rs] == R[rt]; likely = op == 0x14; target = pc + 4 + ((uint32_t)simm << 2); break;
    case 0x05: case 0x15: branch = 1; taken = R[rs] != R[rt]; likely = op == 0x15; target = pc + 4 + ((uint32_t)simm << 2); break;
    case 0x06: case 0x16: branch = 1; taken = (int64_t)R[rs] <= 0; likely = op == 0x16; target = pc + 4 + ((uint32_t)simm << 2); break;
    case 0x07: case 0x17: branch = 1; taken = (int64_t)R[rs] > 0; likely = op == 0x17; target = pc + 4 + ((uint32_t)simm << 2); break;
    case 0x08: case 0x09: SETR(rt, SX32(RS32 + (uint32_t)simm)); break;
    case 0x0A: SETR(rt, (int64_t)R[rs] < (int64_t)simm); break;
    case 0x0B: SETR(rt, R[rs] < (uint64_t)(int64_t)simm); break;
    case 0x0C: SETR(rt, R[rs] & uimm); break;
    case 0x0D: SETR(rt, R[rs] | uimm); break;
    case 0x0E: SETR(rt, R[rs] ^ uimm); break;
    case 0x0F: SETR(rt, SX32(uimm << 16)); break;
    case 0x10: /* COP0 */
        if (rs == 0x00) { /* mfc0 */
            uint32_t v = 0;
            if (rd == 9) v = (uint32_t)(c->icount / 2);   /* Count: deterministic */
            else if (rd == 12) v = 0x20010001;           /* Status (FR=0, CU1) */
            SETR(rt, SX32(v));
        } else if (rs == 0x04) { /* mtc0: ignore */ }
        else if (rs == 0x10 && fn == 0x18) { fault(c, "eret at 0x%08X%c", pc, ' '); }
        break;
    case 0x11: { /* COP1 */
        uint32_t fmt = rs, ft = rt, fs = rd, fd = sa;
        if (fmt == 0x00) { SETR(rt, SX32(c->f[fs])); break; }               /* mfc1 */
        if (fmt == 0x01) { SETR(rt, ((uint64_t)c->f[fs + 1] << 32) | c->f[fs]); break; } /* dmfc1 */
        if (fmt == 0x02) { SETR(rt, SX32(fs == 31 ? c->fcr31 : (fs == 0 ? 0x0B00u : 0))); break; }
        if (fmt == 0x04) { c->f[fs] = RT32; break; }                        /* mtc1 */
        if (fmt == 0x05) { c->f[fs] = (uint32_t)R[rt]; c->f[fs + 1] = (uint32_t)(R[rt] >> 32); break; }
        if (fmt == 0x06) { if (fs == 31) c->fcr31 = RT32; break; }          /* ctc1 */
        if (fmt == 0x08) {                                                  /* bc1 */
            int cond = (c->fcr31 >> 23) & 1;
            branch = 1; target = pc + 4 + ((uint32_t)simm << 2);
            switch (rt & 3) {
            case 0: taken = !cond; break;
            case 1: taken = cond; break;
            case 2: taken = !cond; likely = 1; break;
            case 3: taken = cond; likely = 1; break;
            }
            break;
        }
        if (fmt == 0x10) { /* .s */
            float a = fs_get(c, fs), b = fs_get(c, ft);
            switch (fn) {
            case 0x00: fs_set(c, fd, a + b); break;
            case 0x01: fs_set(c, fd, a - b); break;
            case 0x02: fs_set(c, fd, a * b); break;
            case 0x03: fs_set(c, fd, a / b); break;
            case 0x04: fs_set(c, fd, sqrtf(a)); break;
            case 0x05: fs_set(c, fd, fabsf(a)); break;
            case 0x06: c->f[fd] = c->f[fs]; break;
            case 0x07: fs_set(c, fd, -a); break;
            case 0x0C: c->f[fd] = (uint32_t)round_mode(c, a, 0); break;
            case 0x0D: c->f[fd] = (uint32_t)round_mode(c, a, 1); break;
            case 0x0E: c->f[fd] = (uint32_t)round_mode(c, a, 2); break;
            case 0x0F: c->f[fd] = (uint32_t)round_mode(c, a, 3); break;
            case 0x21: fd_set(c, fd, a); break;
            case 0x24: c->f[fd] = (uint32_t)round_mode(c, a, c->fcr31 & 3); break;
            default:
                if (fn >= 0x30) {
                    int r = fcompare(a, b, fn & 7);
                    c->fcr31 = r ? c->fcr31 | 0x800000 : c->fcr31 & ~0x800000u;
                } else fault(c, "unimpl cop1.s fn 0x%02X at 0x%08X", fn, pc);
            }
            break;
        }
        if (fmt == 0x11) { /* .d */
            double a = fd_get(c, fs), b = fd_get(c, ft);
            switch (fn) {
            case 0x00: fd_set(c, fd, a + b); break;
            case 0x01: fd_set(c, fd, a - b); break;
            case 0x02: fd_set(c, fd, a * b); break;
            case 0x03: fd_set(c, fd, a / b); break;
            case 0x04: fd_set(c, fd, sqrt(a)); break;
            case 0x05: fd_set(c, fd, fabs(a)); break;
            case 0x06: c->f[fd & ~1] = c->f[fs & ~1]; c->f[(fd & ~1) + 1] = c->f[(fs & ~1) + 1]; break;
            case 0x07: fd_set(c, fd, -a); break;
            case 0x0C: c->f[fd] = (uint32_t)round_mode(c, a, 0); break;
            case 0x0D: c->f[fd] = (uint32_t)round_mode(c, a, 1); break;
            case 0x0E: c->f[fd] = (uint32_t)round_mode(c, a, 2); break;
            case 0x0F: c->f[fd] = (uint32_t)round_mode(c, a, 3); break;
            case 0x20: fs_set(c, fd, (float)a); break;
            case 0x24: c->f[fd] = (uint32_t)round_mode(c, a, c->fcr31 & 3); break;
            default:
                if (fn >= 0x30) {
                    int r = fcompare(a, b, fn & 7);
                    c->fcr31 = r ? c->fcr31 | 0x800000 : c->fcr31 & ~0x800000u;
                } else fault(c, "unimpl cop1.d fn 0x%02X at 0x%08X", fn, pc);
            }
            break;
        }
        if (fmt == 0x14) { /* .w */
            int32_t w = (int32_t)c->f[fs];
            if (fn == 0x20) fs_set(c, fd, (float)w);
            else if (fn == 0x21) fd_set(c, fd, (double)w);
            else fault(c, "unimpl cop1.w fn 0x%02X at 0x%08X", fn, pc);
            break;
        }
        if (fmt == 0x15) { /* .l */
            int64_t l = (int64_t)((uint64_t)c->f[(fs & ~1) + 1] << 32 | c->f[fs & ~1]);
            if (fn == 0x20) fs_set(c, fd, (float)l);
            else if (fn == 0x21) fd_set(c, fd, (double)l);
            else fault(c, "unimpl cop1.l fn 0x%02X at 0x%08X", fn, pc);
            break;
        }
        fault(c, "unimpl cop1 fmt 0x%02X at 0x%08X", fmt, pc);
        break;
    }
    case 0x18: case 0x19: SETR(rt, R[rs] + (uint64_t)(int64_t)simm); break; /* daddi(u) */
    case 0x1A: case 0x1B: { /* ldl / ldr : rare; implement via bytes */
        uint32_t a = RS32 + (uint32_t)simm;
        uint64_t v = R[rt];
        if (op == 0x1A) { int k = a & 7; for (int i = 0; i < 8 - k; i++) { int sh = 56 - 8 * i;
            v = (v & ~((uint64_t)0xFF << sh)) | ((uint64_t)rd8(c, a + i) << sh); } }
        else { int k = a & 7; for (int i = 0; i <= k; i++) { int sh = 8 * i;
            v = (v & ~((uint64_t)0xFF << sh)) | ((uint64_t)rd8(c, a - i) << sh); } }
        SETR(rt, v); break; }
    case 0x20: SETR(rt, (uint64_t)(int64_t)(int8_t)rd8(c, RS32 + simm)); break;
    case 0x21: SETR(rt, (uint64_t)(int64_t)(int16_t)rd16(c, RS32 + simm)); break;
    case 0x22: { uint32_t a = RS32 + simm, k = a & 3, w = rd32(c, a & ~3u);
                 uint32_t v = RT32; v = (v & ~(0xFFFFFFFFu << (8 * k))) | (w << (8 * k));
                 SETR(rt, SX32(v)); } break;                                /* lwl */
    case 0x23: SETR(rt, SX32(rd32(c, RS32 + simm))); break;
    case 0x24: SETR(rt, rd8(c, RS32 + simm)); break;
    case 0x25: SETR(rt, rd16(c, RS32 + simm)); break;
    case 0x26: { uint32_t a = RS32 + simm, k = a & 3, w = rd32(c, a & ~3u);
                 uint32_t v = RT32; uint32_t sh = 8 * (3 - k);
                 uint32_t mask = 0xFFFFFFFFu >> sh;
                 v = (v & ~mask) | (w >> sh);
                 SETR(rt, SX32(v)); } break;                                /* lwr */
    case 0x27: SETR(rt, rd32(c, RS32 + simm)); break;                       /* lwu */
    case 0x28: wr8(c, RS32 + simm, RT32); break;
    case 0x29: wr16(c, RS32 + simm, RT32); break;
    case 0x2A: { uint32_t a = RS32 + simm, k = a & 3, w = rd32(c, a & ~3u);
                 uint32_t mask = 0xFFFFFFFFu >> (8 * k);
                 w = (w & ~mask) | (RT32 >> (8 * k)); wr32(c, a & ~3u, w); } break; /* swl */
    case 0x2B: wr32(c, RS32 + simm, RT32); break;
    case 0x2E: { uint32_t a = RS32 + simm, k = a & 3, w = rd32(c, a & ~3u);
                 uint32_t sh = 8 * (3 - k);
                 uint32_t mask = 0xFFFFFFFFu << sh;
                 w = (w & ~mask) | (RT32 << sh); wr32(c, a & ~3u, w); } break; /* swr */
    case 0x2F: break;                                                       /* cache */
    case 0x31: g_fpld = 1; c->f[rt] = rd32(c, RS32 + simm); g_fpld = 0; break;                      /* lwc1 */
    case 0x35: { uint32_t a = RS32 + simm;                                  /* ldc1 */
                 if (MISALIGNED(c, a, 7)) break;
                 g_fpld = 2; c->f[(rt & ~1) + 1] = rd32(c, a); c->f[rt & ~1] = rd32(c, a + 4); g_fpld = 0; } break;
    case 0x37: { uint32_t a = RS32 + simm;                                  /* ld */
                 if (MISALIGNED(c, a, 7)) break;
                 SETR(rt, (uint64_t)rd32(c, a) << 32 | rd32(c, a + 4)); } break;
    case 0x39: wr32(c, RS32 + simm, c->f[rt]); break;                       /* swc1 */
    case 0x3D: { uint32_t a = RS32 + simm;                                  /* sdc1 */
                 if (MISALIGNED(c, a, 7)) break;
                 wr32(c, a, c->f[(rt & ~1) + 1]); wr32(c, a + 4, c->f[rt & ~1]); } break;
    case 0x3F: { uint32_t a = RS32 + simm;                                  /* sd */
                 if (MISALIGNED(c, a, 7)) break;
                 wr32(c, a, (uint32_t)(R[rt] >> 32)); wr32(c, a + 4, (uint32_t)R[rt]); } break;
    default:
        fault(c, "unimpl opcode 0x%02X at 0x%08X", op, pc);
    }

    if (mipsi_cov && pc - mipsi_cov_lo < mipsi_cov_n) {
        uint8_t *cb = &mipsi_cov[(pc - mipsi_cov_lo) >> 2];
        *cb |= 1;
        if (branch) *cb |= taken ? 2 : 4;
    }
    if (branch) {
        if (link) {
            int lr = op == 0x00 ? (int)rd : 31;
            SETR(lr, SX32(pc + 8));
            if (taken && g_obs) g_obs(c, target, pc, g_obs_user);
        }
        if (taken) { *in_delay = 1; *delay_target = target; }
        else if (likely) { *skip_next = 1; }
    }
    *npc_p = npc;
}

/* ---- per-case watchdog of the C side -------------------
 * The ROM side is bounded by mipsi_call's instruction budget; the C side of a
 * differential (a port, a hand port, a mutant) is not. Every validation driver
 * that links this file arms `pp_fault_jmp` (pp_registry.c) around its C run and
 * runs its REF side here with it disarmed. So: a SIGPROF tick every
 * WD_TICK_MS of process CPU; the tick resets the count whenever the C side is
 * not running (pp_fault_jmp NULL), the jmp_buf changed, or a driver-level
 * mipsi_call started since the last tick (mipsi_wd_gen); once one C run has
 * used PP_CASE_SECONDS of CPU (default 60, 0 = off) the tick fails it like a
 * fault: pp_fault_msg = "oracle watchdog: ...", longjmp(*pp_fault_jmp) — the
 * driver records a CAND fault, i.e. FAIL, and goes on with the next case (an
 * infinite-loop mutant is killed instead of hanging the run). Installed by the
 * first mipsi_call; never in production (production links no mipsi). Weak
 * references: a tool linking mipsi without pp_registry.c just never fires. */
extern jmp_buf *pp_fault_jmp __attribute__((weak));
extern char pp_fault_msg[200] __attribute__((weak));
#define WD_TICK_MS 250
volatile unsigned long mipsi_wd_gen, mipsi_wd_fired;
static volatile unsigned long wd_seen_gen, wd_ticks;
static void *volatile wd_seen_jmp;
static long wd_limit_ticks = -1;
static void wd_tick(int sig)
{
    (void)sig;
    jmp_buf *j = &pp_fault_jmp ? pp_fault_jmp : NULL;
    if (!j || (void *)j != wd_seen_jmp || mipsi_wd_gen != wd_seen_gen) {
        wd_seen_jmp = j; wd_seen_gen = mipsi_wd_gen; wd_ticks = 0; return;
    }
    if ((long)++wd_ticks < wd_limit_ticks) return;
    wd_ticks = 0; mipsi_wd_fired++;
    if (&pp_fault_msg) {
        static const char m[] = "oracle watchdog: C side exceeded the per-case CPU limit PP_CASE_SECONDS (infinite loop?)";
        memcpy(pp_fault_msg, m, sizeof m);
    }
    pp_fault_jmp = NULL;   /* the driver re-arms per run */
    longjmp(*j, 1);
}
void mipsi_watchdog_install(void)
{
    if (wd_limit_ticks >= 0) return;
    const char *e = getenv("PP_CASE_SECONDS");
    double sec = e && *e ? atof(e) : 60.0;
    wd_limit_ticks = sec > 0 ? (long)(sec * 1000.0 / WD_TICK_MS + 0.999) : 0;
    if (!wd_limit_ticks) return;
    struct sigaction sa; memset(&sa, 0, sizeof sa);
    sa.sa_handler = wd_tick;
    sa.sa_flags = SA_RESTART | SA_NODEFER;   /* NODEFER: longjmp out of the handler leaves SIGPROF unblocked */
    sigemptyset(&sa.sa_mask);
    sigaction(SIGPROF, &sa, NULL);
    struct itimerval it = { { 0, WD_TICK_MS * 1000 }, { 0, WD_TICK_MS * 1000 } };
    setitimer(ITIMER_PROF, &it, NULL);
}

static int mipsi_call_run(MipsCpu *c, uint32_t addr, uint64_t budget)
{
    if (wd_limit_ticks < 0) mipsi_watchdog_install();
    if (!(&pp_fault_jmp && pp_fault_jmp)) mipsi_wd_gen++;   /* a driver-level (REF) run: new case */
    uint64_t start = c->icount;
    uint32_t saved_ra = (uint32_t)c->r[31];
    c->r[31] = SX32(MIPSI_RET_MAGIC);
    c->pc = addr;
    c->fault = 0;
    int in_delay = 0, skip = 0;
    uint32_t dtarget = 0;
    for (;;) {
        if (c->pc == MIPSI_RET_MAGIC) break;
        if (c->icount - start > budget) { fault(c, "budget exhausted at 0x%08X%c", c->pc, ' '); break; }
        /* entry hooks (only at a fresh instruction boundary, not in a delay slot) */
        for (int i = 0; i < g_nhooks; i++) {
            if (g_hooks[i].addr == c->pc) {
                int hr = g_hooks[i].fn(c, c->pc, g_hooks[i].user);
                if (hr == 2) { c->fault = 2; snprintf(c->fault_msg, sizeof c->fault_msg, "stopped at 0x%08X", c->pc); goto out; }
                if (hr) {
                    c->pc = (uint32_t)c->r[31];
                    goto next;
                }
                break;
            }
        }
        {
            uint32_t npc;
            int was_delay_pending = 0;
            in_delay = 0; skip = 0;
            if (g_pctrace_lo && c->pc >= g_pctrace_lo && c->pc < g_pctrace_hi)
                fprintf(stderr, "    pc %08X\n", c->pc);
            step(c, &npc, &in_delay, &dtarget, &skip);
            if (c->fault) break;
            if (skip) { c->pc = npc + 4; goto next; }
            if (in_delay) {
                /* execute the delay slot */
                uint32_t t = dtarget;
                int d2 = 0, s2 = 0; uint32_t t2 = 0, n2;
                c->pc = npc;
                was_delay_pending = 1;
                step(c, &n2, &d2, &t2, &s2);
                if (c->fault) break;
                c->pc = t;
            } else {
                c->pc = npc;
            }
            (void)was_delay_pending;
        }
    next:;
    }
    c->r[31] = SX32(saved_ra);
    return c->fault ? -1 : 0;
out:
    return c->fault ? -1 : 0;
}

/* the ROM coverage of a run that FAULTED is not evidence (the oracle marks the line
 * INVALID and compares nothing), so a run records into a private buffer that is OR-ed into mipsi_cov only when it
 * returned normally or was stopped on purpose by a hook (fault 2, the oracles' stop=ADDR:N). */
int mipsi_call(MipsCpu *c, uint32_t addr, uint64_t budget)
{
    uint8_t *keep = mipsi_cov;
    uint32_t n = mipsi_cov_n;
    uint8_t *tmp = keep && n ? calloc(n / 4 + 1, 1) : NULL;
    if (tmp) mipsi_cov = tmp;
    int rr = mipsi_call_run(c, addr, budget);
    if (tmp) {
        if (rr == 0 || c->fault == 2)
            for (uint32_t i = 0; i < n / 4 + 1; i++) keep[i] |= tmp[i];
        mipsi_cov = keep;
        free(tmp);
    }
    return rr;
}

