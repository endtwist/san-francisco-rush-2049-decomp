/*
 * tools/native/targeted/b9_shim_diff.c -- differential test of the batch B9 units that diffcheck cannot reach.
 *
 * The libc / libultra functions of tools/native/harness/shims/gen/ (strlen, strcat, memchr, memcpy, memset, modff, guMtxF2L, guMtxIdentF, guMtxIdent,
 * guOrtho, guPerspective, osSetEventMesg) and the vec3_length hand port run in production through a built-in table that has no registry entry, so
 * the recorder never sees them and diffcheck reports NOSRC. This program replaces the recording: the unconverted file (compiled from the reference
 * tree with its three symbols renamed to ref_*) and the native file (renamed to lib_*) run on the same random and boundary inputs; the reference on
 * the emulated memory with its callees (sinf, cosf, __osDisableInt, ...) executed for real by the production library, the native one on plain C
 * arrays and the native globals. Return value, every byte or word written and every byte or word left alone are compared (floats by their bits).
 * tools/native/targeted/b9_shim_diff.sh builds and runs it.
 *
 * osGetThreadId, osScAddClient and update_viewport work on platform objects (thread record, scheduler, VI mode) whose words the model keeps as plain
 * members: for these the random state is written into the emulated memory, n64_import turns it into the native state, the reference port runs on the
 * memory, the native thunk on the native state, and every word the routine can touch is compared through n64_peek_u32 (all of them, written or not).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

/* reference side (the unconverted ports), mirror addresses */
u32 ref_strlen(u32 str);
u32 ref_strcat(u32 a0, u32 a1);
u32 ref_memchr(u32 src, u32 c, s32 count);
u32 ref_memcpy(u32 s1, u32 s2, u32 n);
u32 ref_memset(u32 dest, s32 c, u32 n);
f32 ref_modff(f32 input, u32 ip);
void ref_guMtxF2L(u32 mf, u32 m);
void ref_guMtxIdentF(u32 mtx);
void ref_guMtxIdent(u32 mtx);
void ref_guOrtho(u32 m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void ref_guPerspective(u32 m, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void ref_osSetEventMesg(u32 event, u32 mq, u32 msg);
f32 ref_vec3_length(u32 v);
s32 ref_osGetThreadId(u32 thread);
void ref_osScAddClient(u32 scheduler, u32 client, u32 queue);
void ref_update_viewport(s32 x, s32 y);
void ref_res_models_mirror_apply(s32 index);
/* native side */
u32 lib_strlen(const u8 *str);
u8 *lib_strcat(u8 *dest, const u8 *src);
const u8 *lib_memchr(const u8 *src, u32 c, s32 count);
u8 *lib_memcpy(u8 *s1, const u8 *s2, u32 n);
u8 *lib_memset(u8 *dest, s32 c, u32 n);
f32 lib_modff(f32 input, f32 *ip);
void lib_guMtxF2L(const f32 mf[4][4], u32 m[16]);
void lib_guMtxIdentF(f32 mf[4][4]);
void lib_guMtxIdent(u32 m[16]);
void lib_guOrtho(u32 m[16], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void lib_guPerspective(u32 m[16], u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void lib_osSetEventMesg(u32 event, struct OSMesgQueue *mq, u32 msg);
f32 lib_vec3_length(const f32 *v);
PPRet n64_thunk_osGetThreadId(const PPArg *a);
PPRet n64_thunk_osScAddClient(const PPArg *a);
PPRet n64_thunk_update_viewport(const PPArg *a);
PPRet n64_thunk_res_models_mirror_apply(const PPArg *a);

/* the callees of the reference ports, run for real: the host's sinf / cosf and an interrupt mask that is always 1 (every call the two sides make is a scalar one) */
#include <math.h>
static u32 dl_log[64][5];
static int n_dl;
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r); (void)sig; (void)label; (void)n;
    switch (addr) {
    case 0x800088F0u: r.f = cosf(args[0].v.f); break;      /* cosf */
    case 0x80008730u: r.f = sinf(args[0].v.f); break;      /* sinf */
    case 0x8000C4B0u: r.i = 1; break;                      /* __osDisableInt */
    case 0x800071D0u: r.i = 1; break;                      /* osSetIntMask (osScAddClient, update_viewport) */
    case 0x80007C68u: for (u32 k = 0; k < args[2].v.i; k++) pp_st_u8(args[0].v.i + k, pp_ld_u8(args[1].v.i + k)); r.i = args[0].v.i; break;   /* memcpy (update_viewport's 80-byte copy) */
    case 0x80007CA0u: break;                               /* osWritebackDCache */
    case 0x80096288u: break;                               /* res_debug_hook */
    case 0x800963E8u: if (n_dl < 64) { dl_log[n_dl][0] = args[0].v.i; dl_log[n_dl][1] = args[1].v.i; dl_log[n_dl][2] = args[2].v.i; dl_log[n_dl][3] = args[3].v.i; dl_log[n_dl][4] = args[4].v.i; } n_dl++; break;   /* display_list_traverse (res_models_mirror_apply) */
    case 0x8000C520u: break;                               /* __osRestoreInt */
    case 0x80009394u: ref_guMtxIdentF(args[0].v.i); break; /* guMtxIdentF: the reference port of the same batch */
    case 0x800091E0u: ref_guMtxF2L(args[0].v.i, args[1].v.i); break;   /* guMtxF2L */
    default: fprintf(stderr, "b9_shim_diff: unexpected call 0x%08X\n", addr); exit(2);
    }
    return r;
}

static u64 rs = 0x9E3779B97F4A7C15ull;
static u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (u32)(rs >> 16); }
static u32 rn(u32 n) { return n ? rnd() % n : 0; }
static f32 bits_f(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }
static u32 f_bits(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }
/* a float: mostly ordinary values, sometimes zero, negative zero, huge, tiny, integral, a random bit pattern */
static f32 rf(void)
{
    switch (rn(12)) {
    case 0: return 0.0f;
    case 1: return -0.0f;
    case 2: return bits_f(rnd());
    case 3: return (f32)((s32)rn(2000) - 1000);
    case 4: return (f32)((s32)rn(2000) - 1000) / 7.0f;
    case 5: return 8388608.0f + (f32)rn(5) - 2.0f;
    case 6: return -(8388608.0f + (f32)rn(5) - 2.0f);
    case 7: return (f32)((s32)rn(200000) - 100000) * 1e-3f;
    case 8: return (f32)rn(100) + 0.5f;
    case 9: return 1.0f - (f32)rn(3) * 1e-7f;
    default: return ((f32)rn(100000) / 100000.0f - 0.5f) * 200.0f;
    }
}

/* a finite float small enough that its 16.16 fixed-point form fits (the converters fault on NaN and on values out of range, as the R4300 does) */
static f32 rf_sane(void)
{
    switch (rn(6)) {
    case 0: return 0.0f;
    case 1: return -0.0f;
    case 2: return (f32)((s32)rn(60000) - 30000);
    case 3: return (f32)((s32)rn(2000) - 1000) / 256.0f;
    case 4: return (f32)((s32)rn(200) - 100) * 1e-6f;
    default: return ((f32)rn(100000) / 100000.0f - 0.5f) * 2000.0f;
    }
}

static int fails, runs;
#define BUF 0x80700000u               /* free RDRAM for the reference's buffers */
static void check(const char *fn, int ok, const char *what, int i)
{
    runs++;
    if (!ok) { if (fails++ < 20) printf("FAIL %s iteration %d: %s\n", fn, i, what); }
}

static void put_bytes(u32 a, const u8 *b, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u8(a + i, b[i]); }
static int same_bytes(u32 a, const u8 *b, u32 n) { for (u32 i = 0; i < n; i++) if (pp_ld_u8(a + i) != b[i]) return 0; return 1; }
/* big-endian words of the mirror <-> host words of the native side */
static void put_words(u32 a, const u32 *w, u32 n) { for (u32 i = 0; i < n; i++) pp_st_u32(a + 4 * i, w[i]); }
static int same_words(u32 a, const u32 *w, u32 n) { for (u32 i = 0; i < n; i++) if (pp_ld_u32(a + 4 * i) != w[i]) return 0; return 1; }

static void fill_bytes(u8 *b, u32 n, int text)
{
    for (u32 i = 0; i < n; i++) b[i] = text ? (u8)(rn(4) == 0 ? 0 : 'a' + rn(3)) : (u8)(rn(3) == 0 ? 0 : rn(256));
}

#define N 20000
int main(void)
{
    int i;
    gc_rdram_init(); pp_rt_init();
    pp_prefer_ports = 0;
    {   /* the degrees-to-radians factor of guPerspective (gOrthoScale, a double at 0x8002D7F0) */
        f64 k = 0.017453292519943295; u64 kb; memcpy(&kb, &k, 8);
        pp_st_u32(0x8002D7F0u, (u32)(kb >> 32)); pp_st_u32(0x8002D7F4u, (u32)kb);
    }
    n64_import(gc_rdram);
    for (i = 0; i < N; i++) {
        u8 a[96], b[96], ra[96], rb[96];
        u32 n, off1, off2;
        if (getenv("B9_TRACE")) fprintf(stderr, "i=%d\n", i);
        /* strlen */
        fill_bytes(a, 64, 1); a[63] = 0; off1 = rn(8);
        put_bytes(BUF + off1, a, 64);
        check("strlen", ref_strlen(BUF + off1) == lib_strlen(a), "length", i);
        /* strcat */
        fill_bytes(a, 40, 1); a[39] = 0; fill_bytes(b, 40, 1); b[39] = 0;
        memcpy(ra, a, 40); memset(ra + 40, 0x55, 40); memcpy(rb, b, 40);
        off1 = rn(8); off2 = 128 + rn(8);
        put_bytes(BUF + off1, ra, 80); put_bytes(BUF + off2, rb, 40);
        { u32 r = ref_strcat(BUF + off1, BUF + off2); u8 *d = lib_strcat(ra, rb);
          check("strcat", r == BUF + off1 && d == ra && same_bytes(BUF + off1, ra, 80), "result", i); }
        /* memchr */
        fill_bytes(a, 64, 0); n = rn(70); off1 = rn(8);
        put_bytes(BUF + off1, a, 64);
        { u32 c = rn(4) == 0 ? 256 + rn(300) : (rn(2) ? a[rn(64)] : rn(256)); n = n > 64 ? 64 : n;
          u32 r = ref_memchr(BUF + off1, c, (s32)n); const u8 *p = lib_memchr(a, c, (s32)n);
          check("memchr", r == (p ? BUF + off1 + (u32)(p - a) : 0), "found", i); }
        /* memcpy: separate and overlapping ranges, forward byte copy */
        fill_bytes(a, 96, 0); n = rn(48); off1 = rn(40); off2 = rn(40);
        memcpy(b, a, 96);
        put_bytes(BUF, a, 96);
        { u32 r = ref_memcpy(BUF + off1, BUF + off2, n); u8 *p = lib_memcpy(b + off1, b + off2, n);
          check("memcpy", r == BUF + off1 && p == b + off1 && same_bytes(BUF, b, 96), "bytes", i); }
        /* memset */
        fill_bytes(a, 96, 0); n = rn(60); off1 = rn(20);
        memcpy(b, a, 96); put_bytes(BUF, a, 96);
        { s32 c = (s32)rnd(); if (rn(3) == 0) c = 0;
          u32 r = ref_memset(BUF + off1, c, n); u8 *p = lib_memset(b + off1, c, n);
          check("memset", r == BUF + off1 && p == b + off1 && same_bytes(BUF, b, 96), "bytes", i); }
        /* modff */
        { f32 x = rf(), ipn = 0.0f; u32 ipa = (rn(2) ? 0x8081A600u : BUF) + 4 * rn(8);
          pp_st_u32(ipa, 0xA5A5A5A5u);
          f32 r = ref_modff(x, ipa); f32 s = lib_modff(x, &ipn);
          check("modff", f_bits(r) == f_bits(s) && pp_ld_u32(ipa) == f_bits(ipn), "result", i); }
        /* guMtxF2L */
        { f32 mf[4][4]; u32 m[16], mm[16]; u32 j;
          for (j = 0; j < 16; j++) { mf[j / 4][j % 4] = rf_sane(); m[j] = rnd(); mm[j] = m[j]; }
          for (j = 0; j < 16; j++) pp_st_f32(BUF + 4 * j, mf[j / 4][j % 4]);
          put_words(BUF + 256, m, 16);
          ref_guMtxF2L(BUF, BUF + 256); lib_guMtxF2L((const f32 (*)[4])mf, mm);
          check("guMtxF2L", same_words(BUF + 256, mm, 16), "words", i); }
        /* guMtxIdentF */
        { f32 mf[4][4]; u32 j; for (j = 0; j < 16; j++) { mf[j / 4][j % 4] = rf(); pp_st_f32(BUF + 4 * j, mf[j / 4][j % 4]); }
          ref_guMtxIdentF(BUF); lib_guMtxIdentF(mf);
          for (j = 0; j < 16; j++) if (pp_ld_u32(BUF + 4 * j) != f_bits(mf[j / 4][j % 4])) break;
          check("guMtxIdentF", j == 16, "words", i); }
        /* guMtxIdent */
        { u32 m[16], j; for (j = 0; j < 16; j++) m[j] = rnd();
          put_words(BUF + 256, m, 16);
          ref_guMtxIdent(BUF + 256); lib_guMtxIdent(m);
          check("guMtxIdent", same_words(BUF + 256, m, 16), "words", i); }
        /* guOrtho */
        { u32 m[16], j; f32 l = (f32)((s32)rn(2000) - 1000) / 4.0f, bt = (f32)((s32)rn(2000) - 1000) / 4.0f, nr = (f32)((s32)rn(2000) - 1000) / 4.0f;
          f32 r = l + (f32)(8 + rn(1000)) / 8.0f, t = bt + (f32)(8 + rn(1000)) / 8.0f, f = nr + (f32)(8 + rn(1000)) / 8.0f, sc = (f32)rn(200) / 10.0f;
          if (rn(4) == 0) { r = l - (f32)(8 + rn(1000)) / 8.0f; f = nr - (f32)(8 + rn(1000)) / 8.0f; }
          for (j = 0; j < 16; j++) m[j] = rnd();
          put_words(BUF + 256, m, 16);
          ref_guOrtho(BUF + 256, l, r, bt, t, nr, f, sc); lib_guOrtho(m, l, r, bt, t, nr, f, sc);
          check("guOrtho", same_words(BUF + 256, m, 16), "words", i); }
        /* guPerspective */
        { u32 m[16], j; u16 pn = 0x1234; int use_pn = rn(4) != 0;
          f32 fovy = (f32)(10 + rn(120)), aspect = 1.0f + (f32)rn(100) / 50.0f, nr = (f32)(1 + rn(50)), fr = nr + (f32)(10 + rn(2000)), sc = (f32)rn(40) / 8.0f;
          if (rn(8) == 0) { nr = 0.5f; fr = 1.0f; }
          if (rn(8) == 0) { nr = (f32)(1 + rn(10)); fr = nr - 0.5f - (f32)rn(5); }
          if (rn(8) == 0) fovy = -fovy;
          for (j = 0; j < 16; j++) m[j] = rnd();
          put_words(BUF + 256, m, 16); pp_st_u16(BUF + 400, 0x1234);
          ref_guPerspective(BUF + 256, use_pn ? BUF + 400 : 0, fovy, aspect, nr, fr, sc);
          lib_guPerspective(m, use_pn ? &pn : NULL, fovy, aspect, nr, fr, sc);
          check("guPerspective", same_words(BUF + 256, m, 16) && pp_ld_u16(BUF + 400) == pn, "words", i); }
        /* vec3_length */
        { f32 v[3]; u32 j; for (j = 0; j < 3; j++) { v[j] = rf(); pp_st_f32(BUF + 4 * j, v[j]); }
          f32 r = ref_vec3_length(BUF), s = lib_vec3_length(v);
          check("vec3_length", f_bits(r) == f_bits(s) || (r != r && s != s), "length", i); }
        /* osSetEventMesg: the event table and flags; event 14 with the shutdown flag and the event flag set takes no send */
        if (i % 4 == 0) {
            u32 ev = rn(16), mq = 0x80700800u + 4 * rn(8), msg = rnd(), shut = rn(2), flag = rn(2);
            if (ev == 14 && shut && !flag) flag = 1;       /* the send path is not run here: it would send twice to the same queue */
            pp_st_u32(0x8002C36Cu, shut); pp_st_u32(0x8002C350u, flag);
            __osShutdown = shut; gEventTypeFlag = flag;
            pp_st_u32(0x80036710u + ev * 8, 0); pp_st_u32(0x80036714u + ev * 8, 0);
            osEventStateTab[ev].messageQueue = 0; osEventStateTab[ev].message = 0;
            ref_osSetEventMesg(ev, mq, msg); lib_osSetEventMesg(ev, (struct OSMesgQueue *)n64_map_host(mq), msg);
            check("osSetEventMesg", pp_ld_u32(0x80036710u + ev * 8) == osEventStateTab[ev].messageQueue && pp_ld_u32(0x80036714u + ev * 8) == osEventStateTab[ev].message
                  && pp_ld_u32(0x8002C350u) == gEventTypeFlag, "table", i);
        }

        /* osGetThreadId, osScAddClient, update_viewport: platform objects, compared through the state (see the header) */
        if (i % 10 == 0) {
            u32 j;
            /* osGetThreadId: the thread record at 0x80700000 + 0x40 * n, the running thread word 0x8002C3E0 */
            { u32 ta = 0x80700000u + 0x40u * rn(4), tb = 0x80700000u + 0x40u * rn(4);
              for (j = 0; j < 4; j++) { pp_st_u32(0x80700000u + 0x40u * j + 20, rnd()); }
              pp_st_u32(0x8002C3E0u, ta);
              n64_import(gc_rdram);
              { u32 arg = rn(3) == 0 ? 0 : tb; PPArg pa = pp_ai(arg);
                s32 r = ref_osGetThreadId(arg); PPRet q = n64_thunk_osGetThreadId(&pa);
                check("osGetThreadId", (u32)r == q.i, "id", i); } }
            /* osScAddClient */
            { u32 sc = 0x80700400u, ca = 0x80700800u + 8u * rn(8), qa = 0x80700C00u + 0x20u * rn(4);
              u32 w[4], k;
              for (k = 0; k < 4; k++) w[k] = rn(3) == 0 ? 0 : 0x80700800u + 8u * rn(8);
              pp_st_u32(sc + 608u, w[0]); pp_st_u32(ca, w[1]); pp_st_u32(ca + 4, w[2]);
              n64_import(gc_rdram);
              { PPArg pa[3]; pa[0] = pp_ai(sc); pa[1] = pp_ai(ca); pa[2] = pp_ai(qa);
                ref_osScAddClient(sc, ca, qa); n64_thunk_osScAddClient(pa);
                check("osScAddClient", pp_ld_u32(sc + 608u) == n64_peek_u32(sc + 608u) && pp_ld_u32(ca) == n64_peek_u32(ca) && pp_ld_u32(ca + 4) == n64_peek_u32(ca + 4), "words", i); } }
            /* update_viewport */
            { u32 k, bad = 0;
              s16 le = (s16)(rn(200) - 20), te = (s16)(rn(100) - 10), xo = (s16)rn(8), yo = (s16)rn(8);
              s16 re = (s16)(le + 200 + rn(500)), be = (s16)(te + 100 + rn(300));
              u32 srcw = 0x80700100u, cur_sel = rn(4);
              s16 xs = (s16)(rn(100) - 30), ys = (s16)(rn(100) - 30);
              pp_st_s16(0x8002EBF8u, (s16)rn(3));
              pp_st_s16(0x8002ECA0u, le); pp_st_s16(0x8002ECA2u, te); pp_st_s16(0x8002ECA4u, re); pp_st_s16(0x8002ECA6u, be);
              pp_st_s16(0x8002ECA8u, xo); pp_st_s16(0x8002ECAAu, yo);
              pp_st_s16(0x8002ECACu, (s16)(1 + rn(640))); pp_st_s16(0x8002ECAEu, (s16)(1 + rn(480)));
              pp_st_s16(0x8002ECB0u, (s16)(rn(40) - 20)); pp_st_s16(0x8002ECB2u, (s16)(rn(40) - 20));
              pp_st_f32(0x8002D4C0u, 0.5f + (f32)rn(100) / 50.0f); pp_st_f32(0x8002D4C4u, 0.5f + (f32)rn(100) / 50.0f);
              for (k = 0; k < 24; k++) pp_st_s16(0x8002AFC8u + 2 * k, (s16)((k & 1) ? (rn(400) + 100) : -(s32)rn(60)));
              for (k = 0; k < 8; k++) pp_st_s16(0x8002AFF8u + 2 * k, (s16)(rn(40) - 20));
              pp_st_u32(0x8002EBFCu, rn(5) == 0 ? 0 : srcw);
              for (k = 0; k < 20; k++) pp_st_u32(srcw + 4 * k, rnd());
              pp_st_u32(srcw + 4 + 28, 256 + rn(2000));                        /* xScale: never 0 (a division) */
              if (rn(2)) pp_st_u32(srcw + 40 + 0 * 20, pp_ld_u32(srcw + 40 + 1 * 20));   /* equal field origins: the other branch */
              for (k = 0; k < 40; k++) pp_st_u32(0x8002EC00u + 4 * k, rnd());
              pp_st_u32(0x8002B010u, rnd()); pp_st_u32(0x8002B014u, cur_sel == 0 ? 0 : cur_sel == 1 ? 0x8002EC00u : cur_sel == 2 ? 0x8002EC50u : 0x80700200u);
              n64_import(gc_rdram);
              { PPArg pa[2]; pa[0] = pp_ai((u32)xs); pa[1] = pp_ai((u32)ys);
                ref_update_viewport(xs, ys); n64_thunk_update_viewport(pa); }
              for (k = 0x8002EC00u; k < 0x8002ECB4u; k += 4) if (pp_ld_u32(k) != n64_peek_u32(k)) bad++;
              if (pp_ld_u32(0x8002B010u) != n64_peek_u32(0x8002B010u) || pp_ld_u32(0x8002B014u) != n64_peek_u32(0x8002B014u)) bad++;
              check("update_viewport", bad == 0, "words", i); }
        }

        /* res_models_mirror_apply: the traversal calls and the mode byte of a slot whose mode differs from the mirror flag (the sessions never reach it) */
        if (i % 10 == 5) {
            u32 k, idx = rn(64), mt = 0x80700A00u, cnt = rn(4), n_ref, bad = 0;
            u32 slot = 0x80156D38u + 20u * idx;
            int flag = (int)rn(2);
            pp_st_u8(slot + 3, rn(4) == 0 ? 0 : 1 + (u8)rn(3)); pp_st_u8(slot + 4, (u8)rn(2));
            pp_st_u8(0x80140A04u, (u8)flag);
            pp_st_u32(0x801161F4u + 8u * idx, mt); pp_st_u32(0x801161F4u + 8u * idx + 4, cnt);
            for (k = 0; k < cnt * 22; k++) pp_st_u32(mt + 4 * k, rn(3) == 0 ? 0 : 0x80600000u + 16u * rn(1000));
            n64_import(gc_rdram);
            { PPArg pa = pp_ai(idx);
              n_dl = 0; ref_res_models_mirror_apply((s32)idx); n_ref = (u32)n_dl; u32 saved[64][5]; memcpy(saved, dl_log, sizeof saved);
              n_dl = 0; n64_thunk_res_models_mirror_apply(&pa);
              if ((u32)n_dl != n_ref) bad++;
              for (k = 0; k < n_ref && k < 64; k++) if (memcmp(saved[k], dl_log[k], sizeof saved[k])) bad++;
              if (pp_ld_u8(slot + 4) != (u8)(n64_peek_u32(slot + 4) >> 24)) bad++;
              check("res_models_mirror_apply", bad == 0, "calls", i); }
        }
    }
    printf("b9_shim_diff: %d comparisons, %d failed\n", runs, fails);
    return fails != 0;
}
