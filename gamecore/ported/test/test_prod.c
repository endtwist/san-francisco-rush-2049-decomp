/* gamecore/ported/test/test_prod.c — PRODUCTION-build smoke test of the
 * ported library (libgamecore_ported.a + core, NO mipsi, NO ROM code):
 *   1. the registry holds every ported function, sorted, lookups work;
 *   2. pp_call to a ported address runs the C port natively (math_utility
 *      0x8008D6B0 copies a 3x3 matrix in the mirror; func_8008B3C8 returns
 *      |v| as f32);
 *   3. pp_call to an UNPORTED address is a loud stub: "STUB: ... pp_call
 *      unported callee" on stderr, zero return, counted — never ROM code.
 * Prints the PASS/FAIL line gc_test_summary() style. */
#include "pp_rt.h"
#include <stdio.h>

static int g_fail, g_checks;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    pp_rt_init();
    /* 1. registry */
    CHECK(pp_registry_count > 0, "empty registry");
    for (int i = 1; i < pp_registry_count; i++)
        CHECK(pp_registry[i - 1]->addr < pp_registry[i]->addr, "registry not sorted at %d", i);
    CHECK(pp_lookup(0x8008D6B0u) && !strcmp(pp_lookup(0x8008D6B0u)->name, "math_utility"), "lookup math_utility");
    CHECK(pp_lookup_name("math_utility") == pp_lookup(0x8008D6B0u), "lookup by name");
    CHECK(pp_hand_table == NULL, "production test links no hand adapters");

    /* 2. native dispatch */
    for (int i = 0; i < 9; i++) gc_wf32(0x80300000u + 4 * i, (f32)(i + 1) * 0.5f);
    long before = pp_port_calls;
    pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x80300000u), pp_ai(0x80300100u));
    CHECK(pp_port_calls == before + 1, "math_utility not dispatched to the C port");
    for (int i = 0; i < 9; i++)
        CHECK(gc_rf32(0x80300100u + 4 * i) == (f32)(i + 1) * 0.5f, "math_utility copy word %d", i);
    gc_wf32(0x80300200u, 3.0f); gc_wf32(0x80300204u, 4.0f); gc_wf32(0x80300208u, 12.0f);
    f32 mag = pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(0x80300200u));
    CHECK(mag == 13.0f, "func_8008B3C8 |(3,4,12)| = %g, want 13", (double)mag);

    /* 3. unported callee: loud stub, zero result, no ROM */
    CHECK(pp_lookup(0x800D1CE0u) == NULL, "0x800D1CE0 unexpectedly ported");
    long ub = pp_unported_calls;
    u32 r = pp_call_i(0x800D1CE0u, "if", "car_setup_confirm", 2, pp_ai(1), pp_af(2.0f));
    CHECK(r == 0 && pp_unported_calls == ub + 1, "unported call returned %u / not counted", r);
    pp_call_i(0x800D1CE0u, "if", "car_setup_confirm", 2, pp_ai(1), pp_af(2.0f));   /* second: silent */

    printf("%s ported production smoke test: %d/%d checks (%d registered ports, %ld native calls, %ld stubbed)\n",
           g_fail ? "FAIL" : "PASS", g_checks - g_fail, g_checks, pp_registry_count, pp_port_calls, pp_unported_calls);
    return g_fail ? 1 : 0;
}
