/*
 * tools/native/targeted/r3_vsprintf_diff.c -- differential test of vsprintf, modf, __ecvt_internal and __round_helper (round 3, U2-types-model).
 *
 * No session calls these four (NOCASES). The unconverted file (compiled from the reference tree with its symbols renamed to ref_*) runs on the
 * emulated memory, its callees (memcpy, strlen, memchr, __isinf, __isnan) answered by the host; the native file (nat_*) runs on plain C
 * buffers. Random formats (flags, width, precision, `*`, length modifiers, every conversion and some invalid ones) with random arguments (integers
 * at their boundaries, doubles of every magnitude, 0, -0, Inf, NaN, strings, a null string, %n cells), and random digit strings for __round_helper
 * and __ecvt_internal. Output text, return value, every byte of the buffers and every written cell are compared.
 * tools/native/targeted/r3_vsprintf_diff.sh builds and runs it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "pp_rt.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_nb.h"

typedef struct NatVa { const u8 *bytes; u32 size; u32 pos; } NatVa;
f64 ref_modf(f64 input, u32 ip);
s32 ref_vsprintf(u32 fp, u32 fmt0, u32 ap);
s32 ref___ecvt_internal(f64 number, s32 prec, s32 flags, u32 signp, s32 fmtch, u32 startp, u32 endp);
u32 ref___round_helper(f64 value, u32 exponent, u32 start, u32 end, u8 nextDigit, u32 sign);
f64 nat_modf(f64 input, f64 *ip);
s32 nat_vsprintf(u8 *output, const u8 *fmt, NatVa *va);
s32 nat___ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp);
u8 *nat___round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign);

PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r); (void)sig; (void)label; (void)n;
    switch (addr) {
    case 0x80007C68u: { u32 k; for (k = 0; k < args[2].v.i; k++) pp_st_u8(args[0].v.i + k, pp_ld_u8(args[1].v.i + k)); r.i = args[0].v.i; break; }   /* memcpy */
    case 0x80007C40u: { u32 k = 0; while (pp_ld_u8(args[0].v.i + k)) k++; r.i = k; break; }                                                       /* strlen */
    case 0x80002730u: { u32 k; r.i = 0; for (k = 0; k < args[2].v.i; k++) if (pp_ld_u8(args[0].v.i + k) == args[1].v.i) { r.i = args[0].v.i + k; break; } break; }   /* memchr */
    case 0x80002C60u: r.i = isinf(args[0].v.d) ? 1 : 0; break;     /* the ROM's __isnan body: +-Inf (vsprintf names it __isinf) */
    case 0x80002BF0u: r.i = isnan(args[0].v.d) ? 1 : 0; break;     /* the ROM's __isinf body: NaN */
    default: fprintf(stderr, "r3_vsprintf_diff: unexpected call 0x%08X\n", addr); exit(2);
    }
    return r;
}

static u64 rs = 0x9E3779B97F4A7C15ull;
static u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (u32)(rs >> 16); }
static u32 rn(u32 n) { return n ? rnd() % n : 0; }
static int fails, runs;
static void check(const char *fn, int ok, const char *what, int i, const char *detail)
{
    runs++;
    if (!ok && fails++ < 30) printf("FAIL %s iteration %d: %s [%s]\n", fn, i, what, detail ? detail : "");
}
static void put_bytes(u32 a, const u8 *b, u32 n) { u32 i; for (i = 0; i < n; i++) pp_st_u8(a + i, b[i]); }
static int same_bytes(u32 a, const u8 *b, u32 n) { u32 i; for (i = 0; i < n; i++) if (pp_ld_u8(a + i) != b[i]) return 0; return 1; }
static u64 d_bits(f64 d) { u64 u; memcpy(&u, &d, 8); return u; }
static f64 bits_d(u64 u) { f64 d; memcpy(&d, &u, 8); return d; }

#define REFBUF 0x80700000u            /* mirror memory for the reference side */
#define NATSTR 0x80780000u            /* N64 address the native side's string / cell area is registered at */
static u8 natmem[0x1000];             /* host side of that area */
static u32 rcell;                      /* next free byte of the string part of the area (the %n cells are the last 64 bytes) */
static int cell_short[8];              /* the %n cell takes a halfword (h) */

/* a double: ordinary values, boundaries, specials */
static f64 rd(void)
{
    switch (rn(20)) {
    case 16: return (rn(2) ? 1 : -1) * (2251799813685248.0 + (f64)rn(2000000) * 0.5 + (f64)rn(2) * 0.25);   /* ulp 0.5 / 0.25 range: the rounding of modf's t */
    case 17: return (rn(2) ? 1 : -1) * nextafter((f64)(1 + rn(100000)), 0.0);
    case 18: return (rn(2) ? 1 : -1) * (4503599627370496.0 - (f64)rn(4) * 0.5);
    case 19: return (rn(2) ? 1 : -1) * ((f64)(1 + rn(1000)) + (f64)rn(4) * 0.5);
    case 0: return 0.0;
    case 1: return -0.0;
    case 2: return bits_d((u64)rnd() << 32 | rnd());
    case 3: return (f64)((s32)rn(2000000) - 1000000);
    case 4: return (f64)((s32)rn(2000000) - 1000000) / 1000.0;
    case 5: return (f64)rn(100) + 0.5;
    case 6: return pow(10.0, (double)((s32)rn(60) - 30)) * (double)(1 + rn(9));
    case 7: return 9.99999 + (f64)rn(5) * 1e-6;
    case 8: return 0.9999 + (f64)rn(5) * 1e-5;
    case 9: return (rn(2) ? 1 : -1) * INFINITY;
    case 10: return NAN;
    case 11: return pow(10.0, (double)((s32)rn(600) - 300));
    case 12: return 4503599627370496.0 + (f64)rn(5) - 2.0;
    case 13: return (f64)rn(1000) / 8.0;
    case 14: return 0.0001 * (f64)(1 + rn(30)) / 7.0;
    default: return ((f64)rn(1000000) / 1000000.0 - 0.5) * 2000.0;
    }
}
static u32 ru(void)
{
    switch (rn(8)) {
    case 0: return 0;
    case 1: return 0xFFFFFFFFu;
    case 2: return 0x80000000u;
    case 3: return rn(10);
    case 4: return 0xFFFFu + rn(3) - 1;
    default: return rnd();
    }
}

/* the argument area of one call: the words as the N64 stack lays them out */
typedef struct Args { u8 b[512]; u32 n; u32 phase; } Args;
static void a_align(Args *a, u32 al) { while (((a->phase + a->n) & (al - 1)) != 0) a->b[a->n++] = (u8)rn(256); }
static void a_word(Args *a, u32 v) { a_align(a, 4); a->b[a->n++] = (u8)(v >> 24); a->b[a->n++] = (u8)(v >> 16); a->b[a->n++] = (u8)(v >> 8); a->b[a->n++] = (u8)v; }
static void a_dbl(Args *a, f64 d) { u64 u = d_bits(d); a_align(a, 8); a_word(a, (u32)(u >> 32)); a_word(a, (u32)u); }

/* a random format with its arguments; the strings and cells the arguments point at are in the area (both sides); returns the format length */
static u32 make_call(u8 *fmt, Args *a, u32 *cells, int *ncells)
{
    u32 n = 0, items = 1 + rn(4), it;
    *ncells = 0;
    for (it = 0; it < items; it++) {
        u32 k;
        if (rn(3) == 0) { for (k = rn(5); k > 0; k--) fmt[n++] = (u8)(rn(6) == 0 ? ' ' : 'a' + rn(3)); }
        fmt[n++] = '%';
        if (rn(8) == 0) { fmt[n++] = '%'; continue; }
        for (k = rn(3); k > 0; k--) fmt[n++] = (u8)" #-+0"[rn(5)];
        if (rn(3) == 0) { if (rn(5) == 0) { fmt[n++] = '*'; a_word(a, rn(4) == 0 ? (u32)-(s32)rn(40) : rn(40)); } else n += (u32)sprintf((char *)fmt + n, "%u", 1 + rn(rn(8) == 0 ? 400 : 40)); }
        if (rn(3) == 0) { fmt[n++] = '.'; if (rn(5) == 0) { fmt[n++] = '*'; a_word(a, rn(4) == 0 ? (u32)-(s32)rn(5) : rn(60)); } else if (rn(2)) n += (u32)sprintf((char *)fmt + n, "%u", rn(rn(6) == 0 ? 400 : 45)); }
        if (rn(4) == 0) fmt[n++] = (u8)"hlL"[rn(3)];
        cell_short[*ncells < 8 ? *ncells : 7] = (fmt[n - 1] == 'h');
        switch (rn(22)) {
        case 0: case 1: case 2: fmt[n++] = (u8)"diD"[rn(3)]; a_word(a, ru()); break;
        case 3: case 4: fmt[n++] = (u8)"ouUbBxXO"[rn(8)]; a_word(a, ru()); break;
        case 5: fmt[n++] = 'c'; a_word(a, rnd()); break;
        case 6: case 7: case 8: case 9: case 10: case 11: case 12: fmt[n++] = (u8)"eEfgG"[rn(5)]; a_dbl(a, rd()); break;
        case 13: case 14: {
            fmt[n++] = 's';
            if (rn(6) == 0) a_word(a, 0);
            else { u32 len = rn(30), base = NATSTR + rcell; u32 j; for (j = 0; j < len; j++) natmem[rcell + j] = (u8)('a' + rn(26)); natmem[rcell + len] = 0; rcell += len + 1; a_word(a, base); }
            break; }
        case 15: fmt[n++] = 'p'; a_word(a, ru()); break;
        case 16: fmt[n++] = 'n'; if (*ncells < 8) { u32 base = NATSTR + 0xFC0 + 8 * (u32)*ncells; cells[(*ncells)++] = base; a_word(a, base); } else { fmt[n - 1] = 'd'; a_word(a, 7); } break;
        case 17: fmt[n++] = (u8)"zyqK"[rn(4)]; break;
        default: fmt[n++] = (u8)"diu"[rn(3)]; a_word(a, ru()); break;
        }
    }
    if (rn(3) == 0) for (it = rn(4); it > 0; it--) fmt[n++] = 'z';
    fmt[n] = 0;
    return n;
}

static int n_iter(void) { const char *e = getenv("R3_N"); return e ? atoi(e) : 300000; }
int main(void)
{
    int i;
    gc_rdram_init(); pp_rt_init();
    pp_prefer_ports = 0;
    {   /* the constants the ROM reads from its data segment */
        static const struct { u32 a; const char *s; u32 n; } rod[] = {
            { 0x8002D4D0u, "                ", 16 }, { 0x8002D4E0u, "0000000000000000", 16 }, { 0x8002D4F0u, "Inf", 4 }, { 0x8002D4F4u, "NaN", 4 },
            { 0x8002D4F8u, "0123456789abcdef", 17 }, { 0x8002D50Cu, "(null)", 7 }, { 0x8002D514u, "0123456789ABCDEF", 17 }, { 0x8002D528u, "0123456789abcdef", 17 },
            { 0x8002D53Cu, "bug in vsprintf: bad base", 26 } };
        u32 k;
        for (k = 0; k < sizeof rod / sizeof rod[0]; k++) put_bytes(rod[k].a, (const u8 *)rod[k].s, rod[k].n);
        { f64 fov = 0.01, asp = 0.0001; u64 b1 = d_bits(fov), b2 = d_bits(asp);
          pp_st_u32(0x8002D6C0u, (u32)(b1 >> 32)); pp_st_u32(0x8002D6C4u, (u32)b1); pp_st_u32(0x8002D6C8u, (u32)(b2 >> 32)); pp_st_u32(0x8002D6CCu, (u32)b2); }
    }
    nat_import(gc_rdram);
    nat_foreign_add(NATSTR, sizeof natmem, natmem, sizeof natmem, 1, 1, "r3_vsprintf_diff");

    for (i = 0; i < n_iter(); i++) {
        u8 fmt[512]; Args a; u32 cells[8]; int nc, c; u32 flen; u32 phase = rn(4) == 0 ? 4 : 0;
        static u8 refout[4200], natout[4200]; s32 rr, nr; u32 argbase = REFBUF + 0x2000 + phase; u32 fmtaddr = REFBUF + 0x1000;
        char detail[600];
        memset(natmem, 0, sizeof natmem); rcell = 0;
        memset(&a, 0, sizeof a); a.phase = phase;
        flen = make_call(fmt, &a, cells, &nc);
        /* reference side: format, arguments, strings and cells at the same N64 addresses (the string area is registered natively at NATSTR, written to the mirror there too) */
        put_bytes(fmtaddr, fmt, flen + 1);
        put_bytes(argbase, a.b, a.n);
        put_bytes(NATSTR, natmem, rcell + 4);
        { u32 k; for (k = 0; k < 4200; k++) pp_st_u8(REFBUF + 0x4000 + k, 0xA5); }
        rr = ref_vsprintf(REFBUF + 0x4000, fmtaddr, argbase);
        for (c = 0; c < 4200; c++) refout[c] = pp_ld_u8(REFBUF + 0x4000 + (u32)c);
        { u8 args[544]; NatVa va; memset(args, 0, sizeof args); memcpy(args + phase, a.b, a.n); va.bytes = args; va.size = 544; va.pos = phase;
          memset(natout, 0xA5, sizeof natout);
          nr = nat_vsprintf(natout, fmt, &va); }
        snprintf(detail, sizeof detail, "fmt=\"%s\" ref=\"%.60s\" nat=\"%.60s\" ret %d/%d", fmt, (char *)refout, (char *)natout, rr, nr);
        check("vsprintf", rr == nr && memcmp(refout, natout, 4200) == 0, "output", i, detail);
        { int same = 1, k;
          for (k = 0; k < nc; k++) {
              u32 off = cells[k] - NATSTR;
              if (cell_short[k]) { s16 hv; memcpy(&hv, natmem + off, 2); if ((s16)pp_ld_s16(cells[k]) != hv) same = 0; }
              else { s32 wv; memcpy(&wv, natmem + off, 4); if ((s32)pp_ld_u32(cells[k]) != wv) same = 0; }
          }
          check("vsprintf", same, "cells (%n)", i, detail); }
    }

    for (i = 0; i < n_iter(); i++) {
        /* modf */
        { f64 x = rd(), ipn = 0.0; u32 ipa = REFBUF + 0x100 + 8 * rn(4);
          pp_st_u32(ipa, 0xA5A5A5A5u); pp_st_u32(ipa + 4, 0xA5A5A5A5u);
          { f64 r = ref_modf(x, ipa); f64 s = nat_modf(x, &ipn); u64 rb = (u64)pp_ld_u32(ipa) << 32 | pp_ld_u32(ipa + 4);
            check("modf", d_bits(r) == d_bits(s) && rb == d_bits(ipn), "result", i, NULL); } }
        /* __round_helper: a digit string with room before it */
        { u8 buf[40], nbuf[40]; u32 len = 1 + rn(10), s0 = 8 + rn(4), e0, k; s32 expo = (s32)rn(30) - 10; u8 sign = rn(2) ? '-' : (u8)rn(3), nsign;
          f64 value = rn(3) == 0 ? 0.0 : rd(); u8 nextDigit = (u8)('0' + rn(10)); int use_exp = rn(2);
          if (value != 0.0 && (isnan(value) || isinf(value) || fabs(value) > 1e15)) value = 0.5;
          if (value != 0.0 && rn(2)) value = fmod(fabs(value), 1.0) * (rn(2) ? 1 : -1);
          memset(buf, 'x', sizeof buf);
          for (k = 0; k < len; k++) buf[s0 + k] = (u8)(rn(3) == 0 ? '9' : rn(5) == 0 ? '0' : '0' + rn(10));
          if (len > 2 && rn(2)) buf[s0 + 1 + rn(len - 2)] = '.';
          if (rn(3) == 0) for (k = 0; k < len; k++) if (buf[s0 + k] != '.') buf[s0 + k] = '9';
          if (rn(4) == 0 && sign == '-') for (k = 0; k < len; k++) if (buf[s0 + k] != '.') buf[s0 + k] = '0';
          if (buf[s0 + len - 1] == '.') buf[s0 + len - 1] = '5';
          e0 = s0 + len - 1;
          memcpy(nbuf, buf, sizeof buf);
          put_bytes(REFBUF + 0x200, buf, sizeof buf); pp_st_u8(REFBUF + 0x300, sign); pp_st_u32(REFBUF + 0x310, (u32)expo);
          nsign = sign;
          { u32 rs_ = ref___round_helper(value, use_exp ? REFBUF + 0x310 : 0, REFBUF + 0x200 + s0, REFBUF + 0x200 + e0, nextDigit, REFBUF + 0x300);
            s32 nexpo = expo; u8 *ns = nat___round_helper(value, use_exp ? &nexpo : NULL, nbuf + s0, nbuf + e0, nextDigit, &nsign);
            check("__round_helper", rs_ == REFBUF + 0x200 + (u32)(ns - nbuf) && same_bytes(REFBUF + 0x200, nbuf, sizeof nbuf) && pp_ld_u8(REFBUF + 0x300) == nsign && (!use_exp || (s32)pp_ld_u32(REFBUF + 0x310) == nexpo), "result", i, NULL); } }
        /* __ecvt_internal */
        { u8 buf[400], nbuf[400]; f64 x = rd(); s32 prec = (s32)rn(rn(5) == 0 ? 40 : 12), flags = rn(2) ? 8 : 0, fmtch = "feEgG"[rn(5)], k; u8 nsign = 0x55;
          if (isnan(x) || isinf(x)) x = 1.5;
          if (fabs(x) > 1e308) x = 1e300;
          for (k = 0; k < 400; k++) buf[k] = nbuf[k] = (u8)(0x40 + rn(20));
          buf[0] = nbuf[0] = 0;
          put_bytes(REFBUF + 0x400, buf, 400); pp_st_u8(REFBUF + 0x3F0, 0x55);
          { s32 r = ref___ecvt_internal(x, prec, flags, REFBUF + 0x3F0, fmtch, REFBUF + 0x400, REFBUF + 0x400 + 348);
            s32 s = nat___ecvt_internal(x, prec, flags, &nsign, fmtch, nbuf, nbuf + 348);
            char d[100]; snprintf(d, sizeof d, "x=%.17g prec=%d flags=%d ch=%c", x, prec, flags, fmtch);
            check("__ecvt_internal", r == s && same_bytes(REFBUF + 0x400, nbuf, 400) && pp_ld_u8(REFBUF + 0x3F0) == nsign, "result", i, d); } }
    }
    printf("r3_vsprintf_diff: %d checks, %d failures\n", runs, fails);
    return fails ? 1 : 0;
}
