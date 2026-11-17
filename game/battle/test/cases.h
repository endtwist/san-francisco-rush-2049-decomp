/* cases.h — differential test-case table (see harness.c). */
#ifndef CASES_H
#define CASES_H
#include "mipsi.h"
#include <stdint.h>

typedef struct CandRet { uint32_t v0, f0; } CandRet;
enum { RET_NONE, RET_V0, RET_F0 };

typedef struct Case {
    const char *name;
    const char *dump;          /* fixture file name (gz) */
    uint32_t target;           /* ROM function under test */
    uint32_t entry;            /* 0 = direct call; else ROM parent to run */
    int occurrence;            /* k-th entry of target while running parent */
    void (*setup)(MipsCpu *);  /* args / documented state edits */
    CandRet (*adapter)(MipsCpu *); /* calls the decompiled C with the args */
    int ret;
    uint32_t min_written;      /* >0: REF must change at least this many bytes,
                                  else FAIL (guards against a case whose target
                                  region already holds the result) */
} Case;

extern const Case g_cases[];
extern const Case g_cases2[];   /* cases2.c: references/battle-mode.md hand ports */
extern const Case g_cases3[];   /* cases3.c: references/battle-mode.md 0x8038AA8C */
extern const Case g_cases4[];   /* cases4.c: batch 15 lane G mutation-kill states */
int run_static_checks(const char *fixdir, const char *only);

void cpu_set_args(MipsCpu *c, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3);
void cpu_set_reg(MipsCpu *c, int r, uint32_t v);
void cpu_stack_arg(MipsCpu *c, int i, uint32_t v);
uint32_t cpu_stack_word(MipsCpu *c, int off);

#define R32(c, n) ((uint32_t)(c)->r[n])
#endif
