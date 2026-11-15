/* VENDORED COPY (debugmenu workstream) of gamecore/frontend/test/mipsi.c — unmodified except include path. Validation oracle only. */
/* Minimal R4300 o32 interpreter — validation oracle only (see mipsi.h). */
#include "mipsi.h"
#include <stdio.h>
#include <math.h>
#include <fenv.h>

void (*mipsi_trace)(u32 pc) = 0;
f32 mipsi_getf(const Cpu *c, int r) { return fe_u2f(c->f[r]); }
void mipsi_setf(Cpu *c, int r, f32 v) { c->f[r] = fe_f2u(v); }
static double getd(const Cpu *c, int r)
{
    uint64_t v = ((uint64_t)c->f[r + 1] << 32) | c->f[r];
    double d; memcpy(&d, &v, 8); return d;
}
static void setd(Cpu *c, int r, double d)
{
    uint64_t v; memcpy(&v, &d, 8);
    c->f[r] = (u32)v; c->f[r + 1] = (u32)(v >> 32);
}

static s32 cvt_w(double x, u32 fcr31, int mode_override)
{
    int mode = mode_override >= 0 ? mode_override : (int)(fcr31 & 3);
    double r;
    switch (mode) {
    case 0: r = nearbyint(x); break;      /* default FE_TONEAREST */
    case 1: r = trunc(x); break;
    case 2: r = ceil(x); break;
    default: r = floor(x); break;
    }
    if (r != r || r >= 2147483648.0 || r < -2147483648.0) return 0x7FFFFFFF;
    return (s32)r;
}

static int fpcmp(double a, double b, u32 cond)
{
    int un = (a != a) || (b != b);
    int res = 0;
    if (un) res = (cond & 1) != 0;
    else {
        if ((cond & 4) && a < b) res = 1;
        if ((cond & 2) && a == b) res = 1;
    }
    return res;
}

#define RS ((ins >> 21) & 31)
#define RT ((ins >> 16) & 31)
#define RD ((ins >> 11) & 31)
#define SA ((ins >> 6) & 31)
#define IMM ((s32)(s16)(ins & 0xFFFF))
#define UIMM (ins & 0xFFFF)
#define FT RT
#define FS RD
#define FD SA

int mipsi_call(Cpu *c, u32 fn, MipsiHook hook, void *ud, long maxsteps)
{
    c->r[31] = MIPSI_RET_MAGIC;
    c->pc = fn;
    u32 npc = fn + 4;
    int in_delay = 0;
    u32 branch_target = 0;
    int branch_pending = 0;
    int link_call = 0;            /* the pending branch is a jal/jalr */
    long steps = 0;

    while (c->pc != MIPSI_RET_MAGIC) {
        if (++steps > maxsteps) { fprintf(stderr, "mipsi: step limit at %08X\n", c->pc); return -1; }
        u32 pc = c->pc;
        if (mipsi_trace) mipsi_trace(pc);
        u8 *p = fe_ptr(pc);
        if (!p) { fprintf(stderr, "mipsi: bad pc %08X\n", pc); return -2; }
        u32 ins = (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
        int took = 0, likely_nullify = 0, is_link = 0;
        u32 target = 0;
        u32 op = ins >> 26;
        c->r[0] = 0;

        switch (op) {
        case 0x00: {
            u32 fu = ins & 63;
            switch (fu) {
            case 0x00: c->r[RD] = c->r[RT] << SA; break;
            case 0x02: c->r[RD] = c->r[RT] >> SA; break;
            case 0x03: c->r[RD] = (u32)((s32)c->r[RT] >> SA); break;
            case 0x04: c->r[RD] = c->r[RT] << (c->r[RS] & 31); break;
            case 0x06: c->r[RD] = c->r[RT] >> (c->r[RS] & 31); break;
            case 0x07: c->r[RD] = (u32)((s32)c->r[RT] >> (c->r[RS] & 31)); break;
            case 0x08: took = 1; target = c->r[RS]; break;
            case 0x09: took = 1; target = c->r[RS]; c->r[RD] = pc + 8; is_link = 1; break;
            case 0x0D: fprintf(stderr, "mipsi: break at %08X\n", pc); return -3;
            case 0x0F: break; /* sync */
            case 0x10: c->r[RD] = c->hi; break;
            case 0x11: c->hi = c->r[RS]; break;
            case 0x12: c->r[RD] = c->lo; break;
            case 0x13: c->lo = c->r[RS]; break;
            case 0x18: { int64_t m = (int64_t)(s32)c->r[RS] * (s32)c->r[RT]; c->lo = (u32)m; c->hi = (u32)(m >> 32); } break;
            case 0x19: { uint64_t m = (uint64_t)c->r[RS] * c->r[RT]; c->lo = (u32)m; c->hi = (u32)(m >> 32); } break;
            case 0x1A: { s32 a = (s32)c->r[RS], b = (s32)c->r[RT];
                         if (b == 0) { c->lo = a < 0 ? 1 : 0xFFFFFFFF; c->hi = (u32)a; }
                         else if (a == (s32)0x80000000 && b == -1) { c->lo = (u32)a; c->hi = 0; }
                         else { c->lo = (u32)(a / b); c->hi = (u32)(a % b); } } break;
            case 0x1B: { u32 a = c->r[RS], b = c->r[RT];
                         if (b == 0) { c->lo = 0xFFFFFFFF; c->hi = a; } else { c->lo = a / b; c->hi = a % b; } } break;
            case 0x20: case 0x21: c->r[RD] = c->r[RS] + c->r[RT]; break;
            case 0x22: case 0x23: c->r[RD] = c->r[RS] - c->r[RT]; break;
            case 0x24: c->r[RD] = c->r[RS] & c->r[RT]; break;
            case 0x25: c->r[RD] = c->r[RS] | c->r[RT]; break;
            case 0x26: c->r[RD] = c->r[RS] ^ c->r[RT]; break;
            case 0x27: c->r[RD] = ~(c->r[RS] | c->r[RT]); break;
            case 0x2A: c->r[RD] = (s32)c->r[RS] < (s32)c->r[RT]; break;
            case 0x2B: c->r[RD] = c->r[RS] < c->r[RT]; break;
            default: fprintf(stderr, "mipsi: unimpl SPECIAL %02X at %08X (%08X)\n", fu, pc, ins); return -4;
            }
        } break;
        case 0x01: {
            s32 v = (s32)c->r[RS];
            u32 rt = RT, cond;
            switch (rt) {
            case 0x00: case 0x02: case 0x10: cond = v < 0; break;
            case 0x01: case 0x03: case 0x11: cond = v >= 0; break;
            default: fprintf(stderr, "mipsi: unimpl REGIMM %02X at %08X\n", rt, pc); return -4;
            }
            if (rt & 0x10) { c->r[31] = pc + 8; }
            target = pc + 4 + ((u32)IMM << 2);
            if (cond) took = 1; else if (rt & 2) likely_nullify = 1;
        } break;
        case 0x02: took = 1; target = (pc & 0xF0000000u) | ((ins & 0x03FFFFFF) << 2); break;
        case 0x03: took = 1; target = (pc & 0xF0000000u) | ((ins & 0x03FFFFFF) << 2); c->r[31] = pc + 8; is_link = 1; break;
        case 0x04: case 0x14: target = pc + 4 + ((u32)IMM << 2);
            if (c->r[RS] == c->r[RT]) took = 1; else if (op == 0x14) likely_nullify = 1; break;
        case 0x05: case 0x15: target = pc + 4 + ((u32)IMM << 2);
            if (c->r[RS] != c->r[RT]) took = 1; else if (op == 0x15) likely_nullify = 1; break;
        case 0x06: case 0x16: target = pc + 4 + ((u32)IMM << 2);
            if ((s32)c->r[RS] <= 0) took = 1; else if (op == 0x16) likely_nullify = 1; break;
        case 0x07: case 0x17: target = pc + 4 + ((u32)IMM << 2);
            if ((s32)c->r[RS] > 0) took = 1; else if (op == 0x17) likely_nullify = 1; break;
        case 0x08: case 0x09: c->r[RT] = c->r[RS] + (u32)IMM; break;
        case 0x0A: c->r[RT] = (s32)c->r[RS] < IMM; break;
        case 0x0B: c->r[RT] = c->r[RS] < (u32)IMM; break;
        case 0x0C: c->r[RT] = c->r[RS] & UIMM; break;
        case 0x0D: c->r[RT] = c->r[RS] | UIMM; break;
        case 0x0E: c->r[RT] = c->r[RS] ^ UIMM; break;
        case 0x0F: c->r[RT] = UIMM << 16; break;
        case 0x11: {
            u32 rs = RS;
            if (rs == 0x00) c->r[RT] = c->f[FS];
            else if (rs == 0x02) c->r[RT] = (FS == 31) ? c->fcr31 : 0;
            else if (rs == 0x04) c->f[FS] = c->r[RT];
            else if (rs == 0x06) { if (FS == 31) c->fcr31 = c->r[RT]; }
            else if (rs == 0x08) {
                u32 tf = RT & 1, lk = RT & 2;
                int cc = (c->fcr31 >> 23) & 1;
                target = pc + 4 + ((u32)IMM << 2);
                if (cc == (int)tf) took = 1; else if (lk) likely_nullify = 1;
            } else if (rs == 0x10 || rs == 0x11) {
                u32 fu = ins & 63; int dbl = rs == 0x11;
                double a = dbl ? getd(c, FS) : (double)mipsi_getf(c, FS);
                double b = dbl ? getd(c, FT) : (double)mipsi_getf(c, FT);
                f32 fa = mipsi_getf(c, FS), fb = mipsi_getf(c, FT);
                if (fu >= 0x30) {
                    int r = fpcmp(a, b, fu & 15);
                    if (r) c->fcr31 |= 1u << 23; else c->fcr31 &= ~(1u << 23);
                    break;
                }
                switch (fu) {
                case 0x00: if (dbl) setd(c, FD, a + b); else mipsi_setf(c, FD, fa + fb); break;
                case 0x01: if (dbl) setd(c, FD, a - b); else mipsi_setf(c, FD, fa - fb); break;
                case 0x02: if (dbl) setd(c, FD, a * b); else mipsi_setf(c, FD, fa * fb); break;
                case 0x03: if (dbl) setd(c, FD, a / b); else mipsi_setf(c, FD, fa / fb); break;
                case 0x04: if (dbl) setd(c, FD, sqrt(a)); else mipsi_setf(c, FD, sqrtf(fa)); break;
                case 0x05: if (dbl) setd(c, FD, fabs(a)); else mipsi_setf(c, FD, fabsf(fa)); break;
                case 0x06: if (dbl) { c->f[FD] = c->f[FS]; c->f[FD + 1] = c->f[FS + 1]; } else c->f[FD] = c->f[FS]; break;
                case 0x07: if (dbl) setd(c, FD, -a); else mipsi_setf(c, FD, -fa); break;
                case 0x0C: c->f[FD] = (u32)cvt_w(a, c->fcr31, 0); break;
                case 0x0D: c->f[FD] = (u32)cvt_w(a, c->fcr31, 1); break;
                case 0x0E: c->f[FD] = (u32)cvt_w(a, c->fcr31, 2); break;
                case 0x0F: c->f[FD] = (u32)cvt_w(a, c->fcr31, 3); break;
                case 0x20: if (dbl) mipsi_setf(c, FD, (f32)a); else { fprintf(stderr, "mipsi: cvt.s.s\n"); return -4; } break;
                case 0x21: if (!dbl) setd(c, FD, (double)fa); else { fprintf(stderr, "mipsi: cvt.d.d\n"); return -4; } break;
                case 0x24: c->f[FD] = (u32)cvt_w(a, c->fcr31, -1); break;
                default: fprintf(stderr, "mipsi: unimpl COP1 fmt %X fn %02X at %08X\n", rs, fu, pc); return -4;
                }
            } else if (rs == 0x14) {
                u32 fu = ins & 63; s32 w = (s32)c->f[FS];
                if (fu == 0x20) mipsi_setf(c, FD, (f32)w);
                else if (fu == 0x21) setd(c, FD, (double)w);
                else { fprintf(stderr, "mipsi: unimpl cvt from W %02X at %08X\n", fu, pc); return -4; }
            } else { fprintf(stderr, "mipsi: unimpl COP1 rs %X at %08X\n", rs, pc); return -4; }
        } break;
        case 0x20: c->r[RT] = (u32)(s32)fe_rs8(c->r[RS] + (u32)IMM); break;
        case 0x21: c->r[RT] = (u32)(s32)fe_rs16(c->r[RS] + (u32)IMM); break;
        case 0x23: c->r[RT] = fe_r32(c->r[RS] + (u32)IMM); break;
        case 0x24: c->r[RT] = fe_r8(c->r[RS] + (u32)IMM); break;
        case 0x25: c->r[RT] = fe_r16(c->r[RS] + (u32)IMM); break;
        case 0x22: { u32 a = c->r[RS] + (u32)IMM, sh = (a & 3) * 8; u32 w = fe_r32(a & ~3u);
                     c->r[RT] = (c->r[RT] & ~(0xFFFFFFFFu << sh)) | (w << sh); } break; /* lwl */
        case 0x26: { u32 a = c->r[RS] + (u32)IMM, sh = (3 - (a & 3)) * 8; u32 w = fe_r32(a & ~3u);
                     c->r[RT] = (c->r[RT] & ~(0xFFFFFFFFu >> sh)) | (w >> sh); } break; /* lwr */
        case 0x28: fe_w8(c->r[RS] + (u32)IMM, c->r[RT]); break;
        case 0x29: fe_w16(c->r[RS] + (u32)IMM, c->r[RT]); break;
        case 0x2B: fe_w32(c->r[RS] + (u32)IMM, c->r[RT]); break;
        case 0x2A: { u32 a = c->r[RS] + (u32)IMM, sh = (a & 3) * 8; u32 w = fe_r32(a & ~3u);
                     u32 m = 0xFFFFFFFFu >> sh; fe_w32(a & ~3u, (w & ~m) | (c->r[RT] >> sh)); } break; /* swl */
        case 0x2E: { u32 a = c->r[RS] + (u32)IMM, sh = (3 - (a & 3)) * 8; u32 w = fe_r32(a & ~3u);
                     u32 m = 0xFFFFFFFFu << sh; fe_w32(a & ~3u, (w & ~m) | (c->r[RT] << sh)); } break; /* swr */
        case 0x2F: break; /* cache */
        case 0x31: c->f[FT] = fe_r32(c->r[RS] + (u32)IMM); break;
        case 0x35: { u32 a = c->r[RS] + (u32)IMM; c->f[FT + 1] = fe_r32(a); c->f[FT] = fe_r32(a + 4); } break;
        case 0x39: fe_w32(c->r[RS] + (u32)IMM, c->f[FT]); break;
        case 0x3D: { u32 a = c->r[RS] + (u32)IMM; fe_w32(a, c->f[FT + 1]); fe_w32(a + 4, c->f[FT]); } break;
        default: fprintf(stderr, "mipsi: unimpl opcode %02X at %08X (%08X)\n", op, pc, ins); return -4;
        }
        c->r[0] = 0;

        if (in_delay) {
            /* this instruction was a delay slot; now transfer */
            in_delay = 0;
            if (took || likely_nullify) { fprintf(stderr, "mipsi: branch in delay slot %08X\n", pc); return -5; }
            if (branch_pending) {
                branch_pending = 0;
                if (link_call && hook && hook(branch_target, c, ud)) {
                    c->pc = c->r[31];   /* skip: return to caller */
                } else {
                    c->pc = branch_target;
                }
                link_call = 0;
                npc = c->pc + 4;
                continue;
            }
            c->pc = npc; npc += 4;
            continue;
        }
        if (likely_nullify) { c->pc = pc + 8; npc = pc + 12; continue; }
        if (took || (op >= 0x04 && op <= 0x07) || op == 0x01 || (op == 0x11 && RS == 0x08)) {
            /* branch: delay slot executes next */
            in_delay = 1;
            branch_pending = took;
            branch_target = target;
            link_call = is_link;
            c->pc = pc + 4;
            npc = pc + 8;
            if (!took) branch_pending = 0;
            continue;
        }
        c->pc = npc; npc += 4;
    }
    c->steps = steps;
    return 0;
}
