/* game/tests/oracle/test/test_prod.c — PRODUCTION-build smoke test of the
 * ported library (libgamecore_ported.a + core, NO mipsi, NO ROM code):
 *   1. the MERGED registry (: wave 1 + wave 2) is sorted with one
 *      entry per address, lookups work, and pp_rt_init() installed the hand
 *      adapters (production dispatch = hand > registry > stub);
 *   2. pp_call to a ported address runs the C port natively (mat3_copy
 *      0x8008D6B0 copies a 3x3 matrix in the mirror; vec3_length returns
 *      |v| as f32);
 *   3. 0x800D1CE0 dispatches to the race lane's race_finish_place hand port;
 *   4. pp_call to an UNPORTED address is a loud stub: "STUB: ... pp_call
 *      unported callee" on stderr, zero return, counted — never ROM code;
 *      stub counts are cumulative, the per-frame window is separate.
 * Prints the PASS/FAIL line gc_test_summary() style. */
#include "pp_rt.h"
#include <stdio.h>
#include "rom_calls.h"
#include "../../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

static int g_fail, g_checks;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static PPRet argprobe(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    int ok = a[0].v.i == 7 && pp_cur_nargs == 1;
    for (int i = 1; i < PP_MAXARGS; i++) ok &= a[i].k == 'i' && a[i].v.i == 0;
    r.i = (u32)ok;
    return r;
}

int main(void)
{
    pp_registry_start();
    /* 1. registry */
    CHECK(pp_registry_count > 0, "empty registry");
    for (int i = 1; i < pp_registry_count; i++)
        CHECK(pp_registry[i - 1]->addr < pp_registry[i]->addr, "registry not sorted at %d", i);
    CHECK(pp_lookup(0x8008D6B0u) && !strcmp(pp_lookup(0x8008D6B0u)->name, "mat3_copy"), "lookup math_utility");
    CHECK(pp_lookup_name("mat3_copy") == pp_lookup(0x8008D6B0u), "lookup by name");
    CHECK(pp_hand_table != NULL && pp_hand_count() > 0, "production did not install the hand adapters (pp_hand_install)");
    CHECK(pp_lookup(0x8009F058u) != NULL, "wave-2 port func_8009F058 (loop) not in the merged registry");
    CHECK(pp_lookup(0x800B6788u) != NULL, "wave-2 port 0x800B6788 (musyx) not in the merged registry");

    /* 2. native dispatch */
    for (int i = 0; i < 9; i++) gc_wf32(0x80300000u + 4 * i, (f32)(i + 1) * 0.5f);
    long before = pp_port_calls;
    rom_mat3_copy(0x80300000u, 0x80300100u);
    CHECK(pp_port_calls == before + 1, "math_utility not dispatched to the C port");
    for (int i = 0; i < 9; i++)
        CHECK(gc_rf32(0x80300100u + 4 * i) == (f32)(i + 1) * 0.5f, "math_utility copy word %d", i);
    gc_wf32(0x80300200u, 3.0f); gc_wf32(0x80300204u, 4.0f); gc_wf32(0x80300208u, 12.0f);
    f32 mag = vec3_length(0x80300200u);
    CHECK(mag == 13.0f, "func_8008B3C8 |(3,4,12)| = %g, want 13", (double)mag);

    /* 3. 0x800D1CE0 race_finish_place is registered (race lane hand port,
     *    references/race-rules.md; was this test's "unported" probe until batch 6b) */
    CHECK(pp_lookup(0x800D1CE0u) && !strcmp(pp_lookup(0x800D1CE0u)->name, "race_finish_place")
          && pp_lookup(0x800D1CE0u)->origin == 'h', "0x800D1CE0 is not the race_finish_place hand port");

    /* 4. unported callee: loud stub, zero result, no ROM. Probe = an address
     *    inside a ported function (mat3_copy + 4): never a function entry,
     *    so no future port can make it resolve. */
    const u32 probe = 0x8008D6B4u;
    CHECK(pp_lookup(probe) == NULL, "0x%08X unexpectedly has a port", probe);
    long ub = pp_unported_calls;
    u32 r = pp_call_i(probe, "if", "probe_mid_function", 2, pp_ai(1), pp_af(2.0f));
    CHECK(r == 0 && pp_unported_calls == ub + 1, "unported call returned %u / not counted", r);
    pp_call_i(probe, "if", "probe_mid_function", 2, pp_ai(1), pp_af(2.0f));   /* second: silent */
    {   /* : stub totals are cumulative; the per-frame view is separate */
        u32 sa[64]; long sc[64]; long tot = 0, fr = 0;
        int n = pp_stub_stats(sa, sc, NULL, 64);
        for (int i = 0; i < n && i < 64; i++) if (sa[i] == probe) tot = sc[i];
        CHECK(tot == 2, "cumulative stub count %ld, want 2", tot);
        pp_stub_frame_mark();
        pp_call_i(probe, "if", "probe_mid_function", 2, pp_ai(1), pp_af(2.0f));
        n = pp_stub_frame_stats(sa, sc, NULL, 64);
        for (int i = 0; i < n && i < 64; i++) if (sa[i] == probe) fr = sc[i];
        CHECK(fr == 1, "per-frame stub count %ld, want 1", fr);
        pp_stub_stats_reset();   /* old API: a new frame window only */
        n = pp_stub_stats(sa, sc, NULL, 64);
        for (int i = 0; i < n && i < 64; i++) if (sa[i] == probe) tot = sc[i];
        CHECK(tot == 3, "pp_stub_stats_reset cleared the cumulative count (%ld, want 3)", tot);
    }
    {   /* : a thunk sees PP_MAXARGS PPArgs, 'i' 0 past the
         * caller's count, and the caller's count in pp_cur_nargs */
        static const PPPortInfo t = { "argprobe", 0x8008D6B8u, "i", 'i', 32, argprobe, 'h' };
        pp_hand_add(&t);
        PPArg one[1] = { pp_ai(7) };
        CHECK(pp_call(0x8008D6B8u, "i", "argprobe", 1, one).i == 1, "pp_call: arguments past n not zero-filled / count wrong");
        CHECK(pp_call_i(0x8008D6B8u, "i", "argprobe", 1, pp_ai(7)) == 1, "pp_call_i: arguments past n not zero-filled / count wrong");
    }

    printf("%s ported production smoke test: %d/%d checks (%d registered ports, %ld native calls, %ld stubbed)\n",
           g_fail ? "FAIL" : "PASS", g_checks - g_fail, g_checks, pp_registry_count, pp_port_calls, pp_unported_calls);
    return g_fail ? 1 : 0;
}
