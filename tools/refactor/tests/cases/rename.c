/* rename pass (driven by rename.tsv) */
#include "pp_rt.h"

static void pp_func_800C9590(s32 v);
void pp_func_800E7038(void);
s32 counter;

static void pp_func_800C9590(s32 v)
{
    s32 x = v + 1;          /* local `x` here is renamed (scope pp_func_800C9590) */
    counter += x;
}

void pp_func_800E7038(void)
{
    s32 x = 3;              /* this `x` is another function's: not renamed */
    pp_func_800C9590(x);
    pp_func_800C9590(counter);
    /* strings and comments are not code: "pp_func_800C9590" stays */
    pp_fault("pp_func_800C9590", 0);
}
