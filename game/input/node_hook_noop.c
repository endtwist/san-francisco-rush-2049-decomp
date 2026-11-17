/* OVERRIDE of node_hook_noop (ROM 0x800D52CC, 8 bytes, subsystem input) — hand-maintained.
 *   forked from: gen/input/node_hook_noop.c
 *   generated-hash: 8ce02205a0e1
 *   reason: ROM body is exactly jr ra; nop (0x800D52CC, 8 bytes): the decomp's empty if (node) {} block has no ROM code; the override states the empty body so tools/port/empty.py can classify it (docs/088)
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_node_hook_noop signature, pp_thunk_node_hook_noop and pp_info_node_hook_noop (origin 'o'). */
#include "pp_rt.h"

void pp_node_hook_noop(u32 node);

/* node_hook_noop @ 0x800D52CC: mechanically ported by port.py */
void pp_node_hook_noop(u32 node)
{
    (void)node;   /* ROM 0x800D52CC: jr ra; nop -- no load, no store, v0 untouched */
}

PPRet pp_thunk_node_hook_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_node_hook_noop(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_node_hook_noop = { "node_hook_noop", 0x800D52CCu, "i", 'v', 32, pp_thunk_node_hook_noop, 'o' };
