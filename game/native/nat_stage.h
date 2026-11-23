/*
 * nat_stage.h -- harness glue for a converted function that hands locals to a converted callee.
 *
 * In the end state such a call is a plain C call (`mat3_mul_vec3(vec, out, mat)`): locals are ordinary C locals. Until the whole game
 * switches to native state, diffcheck checks a converted function against the recorded call log of the original, which holds the
 * registry call of the callee (address, arguments) and its recorded effect; a native local has no N64 address, and what the callee
 * wrote into the caller's frame is only in the recording. So under the harness the function issues the registry call (the call is
 * checked against the log, its effect on the state is applied) and takes the results it wrote into locals from the original's frame
 * words; in the end state it makes the direct call. The harness turns the registry's port preference off (pp_prefer_ports == 0, set
 * by harness/dc_main.c; the game runs with it on), which is what NAT_HARNESS() tests:
 *
 *   NAT_CALL(replay_call, direct_call, read_results...)
 *       replay_call   the rom_calls.h macro call with N64 operands: state operands as nat_map_n64(p), a local operand as the address it
 *                     had in the original's frame, NAT_FRAME_ADDR(size, off) (size = the PP_FRAME size of the original, off = the local's slot)
 *       direct_call   the same call on the native function, written with the name in parentheses, `(mat3_mul_vec3)(...)`, to bypass the
 *                     macro of rom_calls.h (the callee's file is linked with --extra: the line is not run under the harness)
 *       read_results  statements that copy the results out of the frame words
 *
 * At the switch NAT_HARNESS() is 0 and NAT_CALL(r, d, ...) is just d: the replay lines vanish.
 */
#ifndef NAT_STAGE_H
#define NAT_STAGE_H
#include <string.h>
#include "pp_rt.h"
#include "native/nat.h"

extern int pp_prefer_ports;
extern u32 pp_sp;
#define NAT_HARNESS() (!pp_prefer_ports)
#define NAT_CALL(replay, direct, ...) do { if (NAT_HARNESS()) { replay; __VA_ARGS__; } else { direct; } } while (0)
/* the original's own frame: a PP_FRAME(fp, size) frame starts at (pp_sp - size) & ~7; the recording holds the callee's results at these addresses */
#define NAT_FRAME_ADDR(size, off) ((((pp_sp) - (u32)(size)) & ~7u) + (u32)(off))

/* Harness hook (tools/native/harness/dc_main.c sets it); defined once, in native/nat_host.c. */
extern void (*nat_stage_hook)(u32 n64, u32 words);

#endif
