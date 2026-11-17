/* registry calls become wrapper calls (tests/cases/rom_calls.h, tests/cases/callwrap.tsv) */
#include "pp_rt.h"
#include <stdint.h>

/* a file's own call macro with the callee as a parameter: not rewritten */
#define MYCALL(x) pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai(x), pp_ai(0), pp_ai(0))
/* pass-through call macros (the front end and the boot layer): their calls, and the macros built on them, are rewritten */
#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define S16(v) ((u32)(s32)(s16)(v))
#define PRINT(x, y, s) CV(0x800B71D4u, "iii", "text_draw", 3, A(S16(x)), A(S16(y)), A(s))
#define WIDTH(s) ((s32)CI(0x800B3FA4u, "ii", "text_width", 2, A(s), A(0)))

s32 callwrap(u32 mq, s32 i, f32 f, u32 *pt)
{
    s32 r;
    u32 u;
    u64 big;
    s16 s;
    f32 g;
    /* a discarded result: the cast goes */
    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(mq), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(i + 1)), pp_ai((u32)-1), pp_ai((u32)(s32)(s16)i));
    /* a (u32) cast on an argument goes; a pointer cast does not; a comma expression keeps its parentheses */
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)pt), pp_ai((u32)(i, 4)), pp_ai(mq + 8));
    /* the result is used */
    r = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai((u32)-1));
    if (pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0)) == 0) r++;
    u = pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0));
    big = pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0));
    s = (s16)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0));
    big += (s64)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0));
    if (pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0)) < 3u) r++;
    /* float and a nested call: the inner one first */
    g = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(f * 2.0f));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3,
              pp_ai((u32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0))), pp_ai(8), pp_ai(mq));
    /* not rewritten: another signature, another kind, a computed address, a macro */
    (s32)pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai(mq), pp_ai(0), pp_ai(1), pp_ai(2));
    pp_call_v(0x800B3FA4u, "ii", "text_width", 2, pp_ai(mq), pp_ai(0));
    pp_call_v(mq, "iii", "text_draw", 3, pp_ai(mq), pp_ai(0), pp_ai(0));
    MYCALL(mq);
    CV(0x800B71D4u, "iii", "text_draw", 3, A(mq), A(i + 1), A((u32)pt));
    r += (s32)CI(0x800B3FA4u, "ii", "text_width", 2, A(mq), pp_ai(0));
    PRINT(i, 8, mq);
    r += WIDTH(mq);
    return r + (s32)u + (s32)big + s + (s32)g;
}
