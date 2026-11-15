/* ============================================================================
 * gamecore/objects/test_oracle.c — ROM-oracle differential test.
 *
 * Runs the ORIGINAL ROM machine code (resident in a real Track 1 race RDRAM
 * dump, fixtures/rdram_r3_full.bin.gz) in the mipsi R4300 interpreter
 * (test/mipsi.c, copied from the battle workstream) and the C port on the
 * SAME start state, then compares all 8 MB of RDRAM plus the ordered list of
 * stubbed calls with their arguments. The start states are synthetic: real
 * object state (objseq_r3 frame 0) with inputs edited to drive the branches
 * the emulator recordings never reach (scale interpolation, model id 0x169
 * texture timer, reverse/STOPSTART at segment 0, anim_path_reset ping-pong
 * direction and key scale, flipbook reverse wrap, trigger state machine,
 * palette types 0-8, ...).
 *
 * What this proves: the C computes exactly what the ROM code computes on
 * those inputs (bit-exact, IEEE single on both sides, same callees). It does
 * NOT prove the inputs are states the game produces — that is what the
 * emulator-sequence tests (test_objects / test_texanim) show for the paths
 * they reach. Every targeted case asserts the ROM actually executed the
 * branch PC it is about, so a case cannot silently stop covering it.
 *
 * Stubbed callees (sound, collision body, object removal) are hooked to
 * return immediately on the ROM side, exactly as the C stubs do nothing; the
 * call sequence + args are compared instead (objects.h ObjCall).
 *
 * Usage: test_oracle <rdram_full.bin> <objseq_r3.bin> [fuzz_cases]
 * ==========================================================================*/
#include "objects.h"
#include "objseq.h"
#include "test/mipsi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ---- coverage window: tex_dl_set_image .. end of anim_object_update ---- */
#define COV_LO 0x800BD080u
#define COV_HI 0x800C1600u
static uint8_t cov_case[(COV_HI - COV_LO) / 4], cov_all[(COV_HI - COV_LO) / 4];
static int covered(u32 pc) { return cov_case[(pc - COV_LO) / 4]; }

static const struct { const char* name; u32 lo, hi; } g_fn[] = {
    { "tex_dl_set_image   0x800BD080", 0x800BD080u, 0x800BD104u },
    { "tex_dl_scroll      0x800BD104", 0x800BD104u, 0x800BD2C8u },
    { "tex_anim_update    0x800BD2C8", 0x800BD2C8u, 0x800BDA24u },
    { "quat_to_mat3       0x800BFBE8", 0x800BFBE8u, 0x800BFD8Cu },
    { "quat_slerp         0x800BFD8C", 0x800BFD8Cu, 0x800C00E0u },
    { "anim_path_orient   0x800C00E0", 0x800C00E0u, 0x800C0294u },
    { "anim_path_position 0x800C04CC", 0x800C04CCu, 0x800C0828u },
    { "mat3_transpose     0x800C0828", 0x800C0828u, 0x800C085Cu },
    { "anim_path_reset    0x800C085C", 0x800C085Cu, 0x800C0AC0u },
    { "anim_object_update 0x800C0AC0", 0x800C0AC0u, 0x800C15FCu },
};

/* ---- ROM-side stub hooks: log like the C stubs, then return ---- */
static ObjCall rom_calls[OBJ_CALLLOG_MAX];
static u32 rom_ncalls;
static u32 rom_unknown_calls;
static f32 memf(u32 a) { u32 p = a & 0x1FFFFFFFu; u32 u = (u32)mipsi_mem[p] << 24 | (u32)mipsi_mem[p+1] << 16 | (u32)mipsi_mem[p+2] << 8 | mipsi_mem[p+3]; return gc_f32_from_bits(u); }
static void rlog(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3, u32 vp)
{
    if (rom_ncalls < OBJ_CALLLOG_MAX) {
        ObjCall* c = &rom_calls[rom_ncalls];
        c->addr = addr; c->a[0] = a0; c->a[1] = a1; c->a[2] = a2; c->a[3] = a3;
        for (int i = 0; i < 3; i++) c->v[i] = vp ? memf(vp + 4 * i) : 0.0f;
    }
    rom_ncalls++;
}
static int hook_stub(MipsCpu* c, uint32_t addr, void* u)
{
    (void)u;
    u32 a0 = (u32)c->r[4], a1 = (u32)c->r[5], a2 = (u32)c->r[6], a3 = (u32)c->r[7], s0 = (u32)c->r[16];
    switch (addr) {
    case 0x800BF1C8u: case 0x800BF45Cu: case 0x800BF394u: rlog(addr, s0, 0, 0, 0, 0); break;
    case 0x800B2D20u: rlog(addr, a0, 0, 0, 0, 0); break;
    case 0x800C0294u: rlog(addr, a0, 0, 0, 0, a1); break;
    case 0x800BF838u: rlog(addr, a0, a1, a2, a3, 0); break;
    case 0x800AB750u: rlog(addr, a0, 0, a2, a3, a1); break;
    case 0x8009079Cu: rlog(addr, a0, 0, 0, 0, 0); break;
    default: break;   /* 0x80090088 / 0x800AFA84: rest of the removal, not logged */
    }
    return 1;   /* jr ra */
}
static const u32 g_stub_addrs[] = { 0x800BF1C8u, 0x800BF45Cu, 0x800BF394u, 0x800B2D20u, 0x800C0294u,
                                    0x800BF838u, 0x800AB750u, 0x80090088u, 0x800AFA84u, 0x8009079Cu };
/* callees that run as ROM code on the oracle side and as C on the port side */
static const u32 g_known_callees[] = { 0x800C04CCu, 0x800C00E0u, 0x800C085Cu, 0x800BFBE8u, 0x800BFD8Cu,
                                       0x8009C3F8u, 0x80008730u, 0x8008D6B0u, 0x800C0828u, 0x800BD104u,
                                       0x800BD080u };
static void call_obs(MipsCpu* c, uint32_t target, uint32_t site, void* u)
{
    (void)c; (void)site; (void)u;
    for (u32 i = 0; i < GC_ARRAY_COUNT(g_stub_addrs); i++) if (g_stub_addrs[i] == target) return;
    for (u32 i = 0; i < GC_ARRAY_COUNT(g_known_callees); i++) if (g_known_callees[i] == target) return;
    if (rom_unknown_calls++ < 4) printf("  unexpected ROM callee 0x%08X from 0x%08X\n", target, site);
}

/* ---- state ---- */
static u8* g_base;          /* 8 MB start snapshot (dump + seq frame 0) */
static MipsCpu g_cpu;
#define MAXOBJ 32
static u32 g_obj[MAXOBJ], g_ar[MAXOBJ], g_task[MAXOBJ];
static int g_n;
static u32 g_pthd[64]; static int g_npthd;

enum { K_UPDATE, K_RESET, K_TEXANIM };
typedef struct { int kind; u32 a0, a1; } Call;

static u32 n_cases, n_pass, n_fail, n_skip, n_fpinv;
static u32 rnd_state = 0x2049C0DEu;
static u32 rnd(void) { u32 x = rnd_state; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return rnd_state = x; }
static f32 frand(f32 lo, f32 hi) { return lo + (hi - lo) * (f32)(rnd() & 0xFFFFFF) / (f32)0x1000000; }

/* run ROM then C from the current gc mirror state. Returns 1 pass, 0 fail,
 * -1 skipped (ROM faulted / did not terminate: C not run). */
static int run_case(const char* name, Call call, int verbose)
{
    memset(cov_case, 0, sizeof cov_case);
    memcpy(mipsi_mem, gc_rdram, GC_RDRAM_SIZE);
    mipsi_init(&g_cpu);
    rom_ncalls = 0; rom_unknown_calls = 0;
    u32 fn = call.kind == K_UPDATE ? 0x800C0AC0u : call.kind == K_RESET ? 0x800C085Cu : 0x800BD2C8u;
    if (call.kind == K_UPDATE) { g_cpu.r[4] = (u64)(s64)(s32)call.a0; g_cpu.r[5] = (u64)(s64)(s32)call.a1; }
    if (call.kind == K_RESET)  { g_cpu.r[4] = (u64)(s64)(s32)call.a0; g_cpu.r[19] = (u64)(s64)(s32)call.a1; }
    int rc = mipsi_call(&g_cpu, fn, 400000);
    n_cases++;
    if (rc != 0) {
        n_skip++;
        if (verbose || getenv("ORACLE_SKIPS")) printf("  SKIP %s: ROM %s\n", name, g_cpu.fault_msg);
        return -1;
    }
    if (g_cpu.fp_invalid) {
        /* the ROM converted NaN / an out-of-range float to an integer: on the
         * R4300 that raises an (unmaskable) Unimplemented Operation exception,
         * and the C cast is undefined behaviour -> no defined result to
         * compare. Happens only for degenerate synthetic inputs (0/0 when a
         * zero-time key is moved through); counted, never silently passed. */
        n_skip++; n_fpinv++;
        if (verbose) printf("  SKIP %s: ROM FPU invalid conversion\n", name);
        return -1;
    }
    for (u32 i = 0; i < GC_ARRAY_COUNT(cov_all); i++) cov_all[i] |= cov_case[i];
    g_obj_ncalls = 0;
    if (call.kind == K_UPDATE) anim_object_update(call.a0, (s32)call.a1);
    else if (call.kind == K_RESET) anim_path_reset((s32)call.a0, call.a1);
    else tex_anim_update(gc_r32(OBJ_G_TICKS));

    int ok = 1; u32 nd = 0;
    for (u32 p = 0; p < GC_RDRAM_SIZE; p += 4) {
        if (memcmp(gc_rdram + p, mipsi_mem + p, 4)) {
            if (nd < 4) printf("  %s: RAM @%08X C %08X ROM %08X\n", name, GC_KSEG0(p),
                               gc_be32(gc_rdram + p), gc_be32(mipsi_mem + p));
            nd++; ok = 0;
        }
    }
    if (rom_unknown_calls) ok = 0;
    if (g_obj_ncalls != rom_ncalls) {
        printf("  %s: stub call count C %u ROM %u\n", name, g_obj_ncalls, rom_ncalls); ok = 0;
    } else {
        for (u32 i = 0; i < rom_ncalls && i < OBJ_CALLLOG_MAX; i++) {
            const ObjCall *a = &g_obj_calls[i], *b = &rom_calls[i];
            int same = a->addr == b->addr;
            for (int j = 0; j < 4; j++) same &= a->a[j] == b->a[j];
            for (int j = 0; j < 3; j++) same &= gc_bits_from_f32(a->v[j]) == gc_bits_from_f32(b->v[j]);
            if (!same) {
                printf("  %s: stub call %u C %08X(%08X %08X %08X %08X | %g %g %g) ROM %08X(%08X %08X %08X %08X | %g %g %g)\n",
                       name, i, a->addr, a->a[0], a->a[1], a->a[2], a->a[3], a->v[0], a->v[1], a->v[2],
                       b->addr, b->a[0], b->a[1], b->a[2], b->a[3], b->v[0], b->v[1], b->v[2]);
                ok = 0; break;
            }
        }
    }
    if (nd > 4) printf("  %s: %u differing words\n", name, nd);
    if (ok) n_pass++; else n_fail++;
    return ok;
}

static void restore(void) { memcpy(gc_rdram, g_base, GC_RDRAM_SIZE); }
#define PTK(path, i) ((path) + (u32)((s32)(i) * 0x44))
static u32 obj_ph(int i) { return gc_r32(g_ar[i]); }
static u32 obj_mrec(int i) { return OBJ_G_MODEL_TBL + (u32)(gc_rs16(g_obj[i] + 0x10) * 0x30); }

/* a targeted case: must pass AND must have executed every listed ROM PC */
static void targeted(const char* name, Call call, const u32* pcs, int npc)
{
    int r = run_case(name, call, 1);
    int hit = 1;
    for (int i = 0; i < npc; i++) if (!covered(pcs[i])) { hit = 0; printf("  %s: ROM PC 0x%08X NOT executed\n", name, pcs[i]); }
    printf("  %-44s %s\n", name, r == 1 && hit ? "ok" : "FAIL");
    GC_CHECK(r == 1, name);
    GC_CHECK(hit, "targeted branch executed");
}

/* object index whose model has no texture animation (mrec+0x14 == -1), so
 * the updater reaches the body/scale sections every frame */
static int pick_plain_obj(int min_npts)
{
    for (int i = 0; i < g_n; i++) {
        u32 ph = obj_ph(i);
        if (gc_rs16(obj_mrec(i) + 0x14) == -1 && gc_rs16(ph + 0x14) >= min_npts) return i;
    }
    return -1;
}

/* common edits to make object i move on segment `seg` with time fraction u */
static void set_moving(int i, int seg, u16 dir, f32 u)
{
    u32 ar = g_ar[i], ph = obj_ph(i), path = gc_r32(ph + 0x1C);
    gc_w32(ph + 0x10, gc_r32(ph + 0x10) & ~(0x100u | 0x40u | 0x4000u | 0x80u));
    gc_w16(ar + 0x0C, (u16)seg);
    gc_w16(ar + 0x0E, dir);
    u32 p = PTK(path, seg);
    if (gc_rf32(p + 0x38) <= 0.0f) gc_wf32(p + 0x38, 2.0f);
    gc_wf32(ar + 4, gc_rf32(p + 0x38) * u);
}

static void targeted_cases(void)
{
    printf("targeted cases (ROM vs C, branch PC asserted):\n");
    u32 pcs[8];
    int i = pick_plain_obj(3);
    GC_CHECK(i >= 0, "found an object without texture animation");
    if (i < 0) return;
    u32 ph = obj_ph(i), path = gc_r32(ph + 0x1C);
    s16 npts = gc_rs16(ph + 0x14);

    /* --- scale interpolation 0x800C141C..0x800C1574 (forward, mid-segment) --- */
    restore();
    set_moving(i, 1, ANIM_F_FWD, 0.37f);
    for (int k = 0; k < npts; k++) {
        u32 p = PTK(path, k);
        gc_w32(p + 0x40, gc_r32(p + 0x40) & ~(PATHPT_F_NOSCALE | PATHPT_F_HOLDPOS | PATHPT_F_STOP));
        gc_wf32(p + 0x18, 0.5f + 0.75f * k); gc_wf32(p + 0x1C, 2.0f - 0.25f * k); gc_wf32(p + 0x20, 1.0f + 0.5f * k);
    }
    pcs[0] = 0x800C144Cu; pcs[1] = 0x800C14ECu; pcs[2] = 0x800C1470u;
    targeted("scale fwd (rows x lerp(scale))", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 3);
    /* reversed: tt = T - t */
    {
        restore();
        set_moving(i, 1, ANIM_F_REV, 0.61f);
        for (int k = 0; k < npts; k++) {
            u32 p = PTK(path, k);
            gc_w32(p + 0x40, gc_r32(p + 0x40) & ~(PATHPT_F_NOSCALE | PATHPT_F_HOLDPOS | PATHPT_F_STOP));
            gc_wf32(p + 0x18, 3.0f - 0.5f * k); gc_wf32(p + 0x1C, 0.25f + k); gc_wf32(p + 0x20, 1.5f);
        }
        pcs[0] = 0x800C1474u; pcs[1] = 0x800C14EC;
        targeted("scale rev (tt = T - t)", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 2);
    }
    /* last key: next index wraps to 0 regardless of the loop flag */
    restore();
    set_moving(i, npts - 1, ANIM_F_FWD, 0.2f);
    gc_w32(ph + 0x10, gc_r32(ph + 0x10) & ~(PTHD_F_LOOP | PTHD_F_PINGPONG2 | PTHD_F_PINGPONG));
    for (int k = 0; k < npts; k++) {
        u32 p = PTK(path, k);
        gc_w32(p + 0x40, gc_r32(p + 0x40) & ~(PATHPT_F_NOSCALE | PATHPT_F_HOLDPOS | PATHPT_F_STOP));
        gc_wf32(p + 0x18, 1.0f + k); gc_wf32(p + 0x1C, 1.0f + 0.1f * k); gc_wf32(p + 0x20, 4.0f - k);
    }
    gc_wf32(PTK(path, npts - 1) + 0x38, 5.0f);
    pcs[0] = 0x800C1460u; pcs[1] = 0x800C14EC;
    targeted("scale last key (next = 0)", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 2);

    /* --- model texture timer: id 0x169 -> 0.25, 0x16D -> rodata, other -> unchanged --- */
    static const s16 ids[3] = { 0x169, 0x16D, 0x123 };
    static const u32 idpc[3] = { 0x800C122Cu, 0x800C1244u, 0x800C1250u };
    static const char* idn[3] = { "tex timer id 0x169 (= 0.25)", "tex timer id 0x16D (= 0.0425)", "tex timer other id (not re-armed)" };
    for (int k = 0; k < 3; k++) {
        restore();
        u32 mrec = obj_mrec(i);
        gc_w16(mrec + 0x14, (u16)ids[k]);
        gc_wf32(g_task[i] + 0x10, 0.01f);
        gc_w16(g_task[i] + 4, 0);
        gc_w16(g_obj[i] + 0x5A, 4); gc_w16(g_obj[i] + 0x58, 2); gc_w16(g_obj[i] + 0x50, 0);
        pcs[0] = 0x800C121Cu; pcs[1] = idpc[k]; pcs[2] = 0x800C12DCu;
        targeted(idn[k], (Call){ K_UPDATE, g_task[i], 1 }, pcs, k == 2 ? 2 : 3);
    }
    /* frame wrap (fr >= ntex -> 0) and slot write suppressed by PTHD 0x8000 */
    restore();
    gc_w16(obj_mrec(i) + 0x14, 0x169);
    gc_wf32(g_task[i] + 0x10, -0.5f);
    gc_w16(g_task[i] + 4, 3); gc_w16(g_obj[i] + 0x5A, 4); gc_w16(g_obj[i] + 0x58, 5); gc_w16(g_obj[i] + 0x50, 9);
    gc_w32(ph + 0x10, gc_r32(ph + 0x10) | PTHD_F_NOTEXANIM);
    pcs[0] = 0x800C1274u; pcs[1] = 0x800C12D8u;
    targeted("tex frame wrap + NOTEXANIM", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 2);

    /* --- reverse at segment 0 with STOPSTART (0x4000): reset + done flag.
     * key 0 has time 0 so that, without the done flag, the loop would keep
     * stepping (makes the flag observable). --- */
    restore();
    set_moving(i, 0, ANIM_F_REV, 0.9f);
    gc_w32(ph + 0x10, (gc_r32(ph + 0x10) | PTHD_F_STOPSTART | PTHD_F_SFX) & ~PTHD_F_TRIGGERED);
    gc_wf32(g_ar[i] + 4, 0.5f);
    gc_wf32(PTK(path, 0) + 0x38, 0.0f);
    /* key 0: hold position + no scale (T = 0 would give 0/0 in move/scale) */
    gc_w32(PTK(path, 0) + 0x40, PATHPT_F_HOLDPOS | PATHPT_F_NOSCALE);
    gc_w32(PTK(path, 1) + 0x40, gc_r32(PTK(path, 1) + 0x40) & ~PATHPT_F_STOP);
    pcs[0] = 0x800C0F44u; pcs[1] = 0x800C0F94u;
    targeted("rev seg0 STOPSTART: reset, done", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 2);
    /* reverse at segment 0 with PINGPONG2 (0x80): stop + done */
    restore();
    set_moving(i, 0, ANIM_F_REV, 0.9f);
    gc_w32(ph + 0x10, gc_r32(ph + 0x10) | PTHD_F_PINGPONG2);
    gc_wf32(g_ar[i] + 4, 0.5f);
    gc_wf32(PTK(path, 0) + 0x38, 0.0f);
    gc_w32(PTK(path, 0) + 0x40, PATHPT_F_HOLDPOS | PATHPT_F_NOSCALE);
    pcs[0] = 0x800C0F74u;
    targeted("rev seg0 PINGPONG2: stop, done", (Call){ K_UPDATE, g_task[i], 1 }, pcs, 1);

    /* --- anim_path_reset called directly (ROM: seg in a0, obj in s3) --- */
    for (int pp = 0; pp < 2; pp++)
        for (int at_end = 0; at_end < 2; at_end++) {
            restore();
            u32 fl = gc_r32(ph + 0x10) & ~(PTHD_F_PINGPONG | 0xC0u | 0x5000u);
            if (pp) fl |= PTHD_F_PINGPONG | 0x80u | 0x1000u;
            gc_w32(ph + 0x10, fl);
            s32 seg = at_end ? npts - 1 : 1;
            u32 p = PTK(path, seg);
            gc_wf32(p + 0x18, 1.75f); gc_wf32(p + 0x1C, 0.5f); gc_wf32(p + 0x20, 3.0f);
            char nm[64];
            snprintf(nm, sizeof nm, "reset %s seg=%s key scale (1.75,.5,3)", pp ? "PINGPONG" : "plain", at_end ? "last" : "1");
            int np = 0;
            pcs[np++] = (pp && at_end) ? 0x800C0894u : 0x800C08A0u;
            if (pp) { pcs[np++] = 0x800C0958u; pcs[np++] = 0x800C0970u; }
            targeted(nm, (Call){ K_RESET, (u32)seg, g_obj[i] }, pcs, np);
        }

    /* --- flipbook (0x800BD2C8 part 2) reverse direction wrap --- */
    {
        restore();
        gc_w32(OBJ_G_TICKS, 2);
        s8 trk = gc_rs8(0x8014978Cu);
        u32 f = gc_r32(0x8011A31Cu + (u32)(trk * 4));
        GC_CHECK(f != 0 && gc_rs16(f) != 0, "track has flipbooks");
        if (f) {
            gc_w8(0x80156994u, 1);   /* no skip */
            gc_w16(f + 4, 0); gc_w16(f + 6, 0); gc_wf32(f + 8, 0.001f);
            pcs[0] = 0x800BD978u; pcs[1] = 0x800BD990u;
            targeted("flipbook reverse wrap (cur 0 -> n-1)", (Call){ K_TEXANIM, 0, 0 }, pcs, 2);
            restore(); gc_w32(OBJ_G_TICKS, 2); gc_w8(0x80156994u, 1);
            gc_w16(f + 4, 0); gc_w16(f + 6, 2); gc_wf32(f + 8, 0.001f);
            pcs[0] = 0x800BD978u;
            targeted("flipbook reverse step (cur 2 -> 1)", (Call){ K_TEXANIM, 0, 0 }, pcs, 1);
        }
    }
}

/* ---- randomized cases ---- */
static const u32 pthd_bits[] = { 0x1, 0x2, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x1000, 0x2000,
                                 0x4000, 0x8000, 0x100000, 0x200000 };
static const u32 key_bits[] = { 0x2, 0x4, 0x8, 0x10, 0x20, 0x40, 0x1000, 0x10000000 };

static void rand_quat(u32 a)
{
    f32 q[4], n = 0;
    for (int i = 0; i < 4; i++) { q[i] = frand(-1, 1); n += q[i] * q[i]; }
    n = sqrtf(n); if (n < 1e-3f) { q[3] = 1; n = 1; }
    for (int i = 0; i < 4; i++) gc_wf32(a + 4 * i, q[i] / n);
}

static void fuzz_path_object(int i)
{
    u32 obj = g_obj[i], ar = g_ar[i], task = g_task[i], ph = obj_ph(i);
    u32 path = gc_r32(ph + 0x1C);
    s16 npts = gc_rs16(ph + 0x14);
    if (npts < 1) return;
    if (rnd() % 4) {
        u32 fl = 0;
        for (u32 b = 0; b < GC_ARRAY_COUNT(pthd_bits); b++) if (rnd() % 4 == 0) fl |= pthd_bits[b];
        gc_w32(ph + 0x10, fl);
    }
    /* trigger links: make ph+0x18 a real PTHD whose anim points to an AnimRec */
    if (gc_r32(ph + 0x10) & PTHD_F_TRIGGERED) {
        u32 lk = g_pthd[rnd() % g_npthd];
        gc_w32(ph + 0x18, lk);
        gc_w32(lk + 0x20, g_ar[rnd() % g_n]);
        if (rnd() % 2) {
            u32 fl = 0;
            for (u32 b = 0; b < GC_ARRAY_COUNT(pthd_bits); b++) if (rnd() % 3 == 0) fl |= pthd_bits[b];
            gc_w32(lk + 0x10, fl);
        }
    }
    s16 seg = (s16)(rnd() % (u32)npts);
    gc_w16(ar + 0x0C, (u16)seg);
    static const u16 dirs[] = { 4, 8, 4, 8, 0, 0xC, 0x14 };
    gc_w16(ar + 0x0E, dirs[rnd() % GC_ARRAY_COUNT(dirs)]);
    for (int k = 0; k < npts; k++) {
        u32 p = PTK(path, k);
        if (rnd() % 2) {
            u32 kf = 0;
            for (u32 b = 0; b < GC_ARRAY_COUNT(key_bits); b++) if (rnd() % 3 == 0) kf |= key_bits[b];
            gc_w32(p + 0x40, kf);
        }
        u32 r = rnd() % 8;
        if (r == 0) gc_wf32(p + 0x38, 0.0f);
        else if (r < 4) gc_wf32(p + 0x38, frand(0.05f, 4.0f));
        if (rnd() % 2) for (int j = 0; j < 3; j++) gc_wf32(p + 0x18 + 4 * j, frand(0.25f, 4.0f));
        if (rnd() % 3 == 0) gc_wf32(p + 0x3C, frand(0.0f, 150.0f));
        if (rnd() % 3 == 0) gc_wf32(p + 0x34, frand(0.0f, 1500.0f));
        if (rnd() % 4 == 0) rand_quat(p + 0x24);
        if (rnd() % 4 == 0) for (int j = 0; j < 3; j++) gc_wf32(p + 0x0C + 4 * j, frand(-1, 1));
    }
    {
        f32 T = gc_rf32(PTK(path, seg) + 0x38);
        u32 r = rnd() % 4;
        f32 t = r == 0 ? T - gc_rf32(OBJ_G_DT) : r == 1 ? frand(0, 0.2f) : (T > 0 ? T * frand(-0.1f, 1.6f) : frand(0, 2));
        gc_wf32(ar + 4, t);
    }
    u32 mrec = obj_mrec(i);
    static const s16 tid[] = { -1, -1, 0x169, 0x16D, 0x123, 0 };
    if (rnd() % 2) gc_w16(mrec + 0x14, (u16)tid[rnd() % GC_ARRAY_COUNT(tid)]);
    if (rnd() % 3 == 0) gc_w16(mrec + 0x10, (u16)((rnd() % 2) ? 4 : 1));
    gc_wf32(task + 0x10, frand(-0.1f, 0.1f));
    s16 ntex = (s16)(1 + rnd() % 20);
    gc_w16(obj + 0x5A, (u16)ntex);
    gc_w16(obj + 0x58, (u16)(rnd() % 40));
    gc_w16(task + 4, (u16)(rnd() % (u32)(ntex + 2)));
    gc_w16(obj + 0x50, (u16)(rnd() % 60));
    if (rnd() % 10 == 0) gc_w8(obj + 4, gc_r8(obj + 4) & ~2u);
    gc_w8(obj + 0x65, (u8)(rnd() % 8));
    if (rnd() % 12 == 0) { static const u32 g[] = { 0, 8, 0x40000, 0x100 }; gc_w32(OBJ_G_GATE_A, g[rnd() % 4]); }
    if (rnd() % 25 == 0) gc_w32(OBJ_G_GATE_B, 1);
    if (rnd() % 2) gc_w32(OBJ_G_GAMEMODE, 5);
    if (rnd() % 2) {   /* player near the object (sfx radius checks) */
        f32 d = frand(0, 600);
        gc_wf32(OBJ_G_PLAYERPOS + 0x08, gc_rf32(obj + 0x38) + d);
        gc_wf32(OBJ_G_PLAYERPOS + 0x0C, gc_rf32(obj + 0x3C));
        gc_wf32(OBJ_G_PLAYERPOS + 0x10, gc_rf32(obj + 0x40));
    }
}

#define TLUT_SCRATCH 0x807E0000u   /* synthetic TLUTs for palette types 0-8 */
static void fuzz_texanim(void)
{
    gc_w32(OBJ_G_TICKS, 1 + rnd() % 3);
    if (rnd() % 10 == 0) gc_w32(OBJ_G_GATE_A, gc_r32(OBJ_G_GATE_A) ^ 8);
    gc_w8(0x80156994u, (u8)(rnd() % 2));
    s8 trk = gc_rs8(0x8014978Cu);
    u32 e = gc_r32(0x8011A840u + (u32)(trk * 4));
    u32 dl9 = 0, dl10 = 0;
    for (u32 x = e; x && gc_r32(x); x += 0x14) {
        if (gc_r8(x + 9) == 9) dl9 = gc_r32(x + 0x10);
        if (gc_r8(x + 9) == 10) dl10 = gc_r32(x + 0x10);
        if (!gc_r32(x + 0x14)) break;
    }
    int idx = 0;
    for (u32 x = e; x && gc_r32(x); x += 0x14, idx++) {
        gc_wf32(x + 0x0C, frand(-0.05f, 0.06f));
        gc_w16(x + 0x0A, (u16)(rnd() % 20));
        if (rnd() % 3) {
            u8 type = (u8)(rnd() % 12);
            gc_w8(x + 9, type);
            if (type <= 8) {
                u32 tab = TLUT_SCRATCH + (u32)idx * 0x200;
                for (u32 j = 0; j < 0x200; j += 2) gc_w16(tab + j, (u16)rnd());
                gc_w32(x + 0x10, tab);
                s16 a = (s16)(rnd() % 12), b = (s16)(rnd() % 16);
                gc_w16(x + 4, (u16)a); gc_w16(x + 6, (u16)b);
                gc_w8(x + 8, (u8)(s8)((s32)(rnd() % 30) - 3));
            } else if (type <= 10) {
                gc_w32(x + 0x10, type == 9 ? (dl9 ? dl9 : dl10) : (dl10 ? dl10 : dl9));
                gc_w16(x + 6, (u16)(0x40 + rnd() % 0x800));
                gc_w16(x + 4, (u16)((s32)(rnd() % 0x900) - 0x80));
                gc_w8(x + 8, (u8)(s8)((s32)(rnd() % 9) - 4));
            }
        }
        if (!gc_r32(x + 0x14)) break;
    }
    u32 f = gc_r32(0x8011A31Cu + (u32)(trk * 4));
    for (u32 x = f; x && gc_rs16(x); x += 0x14) {
        s16 n = gc_rs16(x);
        if (rnd() % 3 == 0 && n > 1) gc_w16(x, (u16)(1 + rnd() % (u32)n));
        n = gc_rs16(x);
        static const s16 dirs[] = { 0, 1, 0, 1, -1, 2 };
        gc_w16(x + 4, (u16)dirs[rnd() % GC_ARRAY_COUNT(dirs)]);
        gc_w16(x + 6, (u16)((s32)(rnd() % (u32)(n + 1)) - (rnd() % 4 == 0)));
        gc_wf32(x + 8, frand(-0.05f, 0.05f));
        if (rnd() % 4 == 0) {
            u32 txhd = gc_r32(gc_r32(x + 0x10) + (u32)(gc_rs16(x + 2) * 12) + 4);
            gc_w32(txhd + 0x1C, gc_r32(txhd + 0x1C) ^ 0x08000000u);
        }
        if (!gc_rs16(x + 0x14)) break;
    }
}

static void fuzz_cases(u32 n)
{
    u32 pass0 = n_pass, fail0 = n_fail, skip0 = n_skip;
    u32 shown = 0;
    for (u32 c = 0; c < n; c++) {
        restore();
        u32 kind = rnd() % 8;
        char nm[48];
        int r;
        if (kind < 5) {
            int i = (int)(rnd() % (u32)g_n);
            fuzz_path_object(i);
            snprintf(nm, sizeof nm, "fuzz#%u update obj%d", c, i);
            r = run_case(nm, (Call){ K_UPDATE, g_task[i], (rnd() % 30) ? 1u : 0u }, 0);
        } else if (kind < 6) {
            int i = (int)(rnd() % (u32)g_n);
            fuzz_path_object(i);
            s16 npts = gc_rs16(obj_ph(i) + 0x14);
            u32 seg = rnd() % (u32)(npts > 0 ? npts : 1);
            snprintf(nm, sizeof nm, "fuzz#%u reset obj%d", c, i);
            r = run_case(nm, (Call){ K_RESET, seg, g_obj[i] }, 0);
        } else {
            fuzz_texanim();
            snprintf(nm, sizeof nm, "fuzz#%u texanim", c);
            r = run_case(nm, (Call){ K_TEXANIM, 0, 0 }, 0);
        }
        if (r == 0 && shown++ < 3) printf("  (failing case: %s)\n", nm);
    }
    printf("fuzz: %u cases, %u pass, %u FAIL, %u skipped (%u ROM FPU invalid conversion, rest ROM fault / no termination)\n",
           n, n_pass - pass0, n_fail - fail0, n_skip - skip0, n_fpinv);
    GC_CHECK(n_fail == fail0, "fuzz ROM == C");
    if (n) GC_CHECK((n_skip - skip0) * 5 < n, "fuzz skip rate < 20%");
}

int main(int argc, char** argv)
{
    if (argc < 3) { printf("usage: test_oracle <rdram_full.bin> <objseq_r3.bin> [fuzz]\n"); return 2; }
    u32 nfuzz = argc > 3 ? (u32)strtoul(argv[3], 0, 0) : 6000;
    gc_rdram_init();
    if (gc_rdram_load_dump(argv[1]) < 0) { printf("SKIP: cannot load %s\n", argv[1]); return 0; }
    GC_CHECK_U32(gc_r32(0x800C0AC0u), 0x27BDFF08u, "ROM code resident (0x800C0AC0 prologue)");
    GC_CHECK_U32(gc_r32(0x800BD2C8u), 0x3C0E8011u, "ROM code resident (0x800BD2C8)");
    Seq s;
    if (seq_load(argv[2], &s)) { printf("SKIP: cannot load %s\n", argv[2]); return 0; }
    seq_apply(&s, 0);

    for (u32 a = 0x80138880u; a + 0x18 <= 0x80138A80u; a += 0x18) {
        if (gc_r32(a + 0x14) != 0x800C0AC0u || g_n >= MAXOBJ) continue;
        g_task[g_n] = a; g_obj[g_n] = gc_r32(a + 0x0C); g_ar[g_n] = gc_r32(g_obj[g_n] + 0x6C); g_n++;
    }
    for (u32 a = 0x803456D0u; a < 0x803456D0u + 28 * 0x24; a += 0x24) g_pthd[g_npthd++] = a;
    GC_CHECK(g_n == 21, "21 path-object tasks");

    g_base = malloc(GC_RDRAM_SIZE);
    memcpy(g_base, gc_rdram, GC_RDRAM_SIZE);
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    mipsi_cov = cov_case; mipsi_cov_lo = COV_LO; mipsi_cov_len = COV_HI - COV_LO;
    for (u32 k = 0; k < GC_ARRAY_COUNT(g_stub_addrs); k++) mipsi_set_hook(g_stub_addrs[k], hook_stub, 0);
    mipsi_set_call_observer(call_obs, 0);

    /* sanity: one real frame (seq frame 0, all 21 objects) */
    {
        int ok = 1;
        for (int i = 0; i < g_n; i++) {
            restore();
            char nm[32]; snprintf(nm, sizeof nm, "real frame obj%d", i);
            ok &= run_case(nm, (Call){ K_UPDATE, g_task[i], 1 }, 1) == 1;
        }
        restore(); gc_w32(OBJ_G_TICKS, 2);
        ok &= run_case("real frame texanim", (Call){ K_TEXANIM, 0, 0 }, 1) == 1;
        printf("real-state cases (seq r3 frame 0, 21 objects + texanim): %s\n", ok ? "ok" : "FAIL");
        GC_CHECK(ok, "real-state ROM == C");
    }
    targeted_cases();
    fuzz_cases(nfuzz);

    printf("ROM instruction coverage over all oracle cases:\n");
    for (u32 f = 0; f < GC_ARRAY_COUNT(g_fn); f++) {
        u32 n = 0, hit = 0;
        for (u32 pc = g_fn[f].lo; pc < g_fn[f].hi; pc += 4) { n++; hit += cov_all[(pc - COV_LO) / 4]; }
        printf("  %s  %4u / %4u (%5.1f%%)\n", g_fn[f].name, hit, n, 100.0 * hit / n);
    }
    if (getenv("ORACLE_UNCOVERED")) {
        for (u32 f = 0; f < GC_ARRAY_COUNT(g_fn); f++) {
            u32 run = 0;
            for (u32 pc = g_fn[f].lo; pc <= g_fn[f].hi; pc += 4) {
                int h = pc < g_fn[f].hi ? cov_all[(pc - COV_LO) / 4] : 1;
                if (!h) run++;
                else if (run) { printf("  uncovered %08X..%08X (%u)\n", pc - 4 * run, pc - 4, run); run = 0; }
            }
        }
    }
    printf("oracle cases: %u run, %u pass, %u fail, %u skipped\n", n_cases, n_pass, n_fail, n_skip);
    return gc_test_summary("oracle");
}
