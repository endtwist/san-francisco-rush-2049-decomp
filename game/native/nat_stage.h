/*
 * nat_stage.h -- harness glue for a converted function that hands locals to a converted callee.
 *
 * In the end state such a call is a plain C call (`mat3_mul_vec3(vec, out, mat)`); locals have no N64 address. Until the whole game
 * switches to native state, diffcheck checks a converted function against the recorded call log of the original, which holds the
 * registry call of that callee (address, arguments, effect). The function therefore also issues the registry call, for the harness
 * only: NAT_REPLAY(...) runs its argument when the harness has turned the registry's port preference off (pp_prefer_ports == 0, set
 * by harness/dc_main.c; the game runs with it on), so the call is checked against the log and its recorded effect on the state is
 * applied. A local operand is passed as NAT_LOCAL(n), a placeholder address of the shadow stack (the log only requires that a
 * recorded stack operand is some stack address); the callee's result for that operand is the one the direct call computes.
 * The direct call goes after the NAT_REPLAY line and is written with the function name in parentheses, `(mat3_mul_vec3)(...)`, to bypass
 * the rom_calls.h macro of the same name. At the switch NAT_REPLAY is defined empty and the lines vanish.
 */
#ifndef NAT_STAGE_H
#define NAT_STAGE_H
#include "pp_rt.h"

extern int pp_prefer_ports;
#define NAT_REPLAY(call) do { if (!pp_prefer_ports) { call; } } while (0)
#define NAT_LOCAL(n) (0x80810000u + 0x100u * (u32)(n))
#endif
