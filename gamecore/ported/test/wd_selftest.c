/* gamecore/ported/test/wd_selftest.c — self-test of the per-case C-side watchdog
 * in rt/mipsi.c (docs/059 sec. 15). Built and run by gamecore/ported/test.sh:
 *   1. an armed C run that never returns (the shape of an infinite-loop mutant)
 *      must come back through pp_fault_jmp with the watchdog message, within the
 *      limit + 2 s of CPU;
 *   2. the next armed C run (after a driver-level mipsi_call, i.e. a new case)
 *      gets a fresh budget and finishes normally;
 *   3. a second hang right after it is caught as well (the signal stays
 *      deliverable after a longjmp out of the handler).
 * Exit 0 = PASS. Env: PP_CASE_SECONDS is forced to 1 here.
 * Build: cc -Igamecore/ported/rt wd_selftest.c gamecore/ported/rt/mipsi.c -lm */
#include "mipsi.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* the two driver globals of rt/pp_registry.c (defined here: this test links
 * mipsi.c alone, which references them weakly) */
jmp_buf *pp_fault_jmp;
char pp_fault_msg[200];

static double cpu(void)
{
    struct timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

static volatile unsigned long sink;
static void hang(void) { for (;;) sink++; }
static void short_run(void) { double t0 = cpu(); while (cpu() - t0 < 0.6) sink++; }

/* one REF-like driver-level mipsi_call: a `jr ra` at a scratch address */
static void ref_run(void)
{
    MipsCpu c; mipsi_init(&c);
    uint32_t a = 0x80300000u, p = a & 0x1FFFFFFFu;
    static const uint8_t jr_ra_nop[8] = { 0x03, 0xE0, 0x00, 0x08, 0, 0, 0, 0 };
    memcpy(mipsi_mem + p, jr_ra_nop, 8);
    c.r[29] = 0x80380000u;
    mipsi_call(&c, a, 1000);
}

static int armed(void (*fn)(void), double *took)
{
    jmp_buf jb; volatile int faulted = 0; double t0 = cpu();
    pp_fault_jmp = &jb; pp_fault_msg[0] = 0;
    if (setjmp(jb) == 0) fn(); else faulted = 1;
    pp_fault_jmp = NULL;
    *took = cpu() - t0;
    return faulted;
}

int main(void)
{
    setenv("PP_CASE_SECONDS", "1", 1);
    if (!mipsi_mem) mipsi_mem = (uint8_t *)calloc(1, MIPSI_MEM_SIZE);
    int bad = 0; double t;
    ref_run();
    int f1 = armed(hang, &t);
    int ok1 = f1 && strstr(pp_fault_msg, "oracle watchdog") && t < 3.0;
    printf("%s wd_selftest: hanging C run %s after %.2f s CPU (%s)\n", ok1 ? "PASS" : "FAIL",
           f1 ? "failed" : "returned", t, pp_fault_msg);
    bad |= !ok1;
    ref_run();
    int f2 = armed(short_run, &t);
    printf("%s wd_selftest: 0.6 s C run after a new case %s\n", !f2 ? "PASS" : "FAIL", f2 ? "was killed" : "finished");
    bad |= f2;
    ref_run();
    int f3 = armed(hang, &t);
    int ok3 = f3 && strstr(pp_fault_msg, "oracle watchdog") && t < 3.0;
    printf("%s wd_selftest: second hang %s after %.2f s CPU\n", ok3 ? "PASS" : "FAIL", f3 ? "failed" : "returned", t);
    bad |= !ok3;
    printf("wd_selftest: %lu watchdog firings\n", (unsigned long)mipsi_wd_fired);
    return bad;
}
