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
 *       read_results  statements that copy the results out of the frame words: nat_local_f32 / nat_local_f32v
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

static inline f32 nat_local_f32(u32 n64)
{
    u32 w = *nat_cell(n64);
    f32 f;

    memcpy(&f, &w, 4);
    return f;
}

/* Harness hook (tools/native/harness/dc_main.c sets it): called with the N64 address and the word count of every run of frame cells a staging
 * helper below writes; the harness then checks those words against the ones the original's callee read (the recorded `in` words of the
 * call), which it skips for the frame words a native function does not stage. A weak definition: production builds that include this header
 * link without the harness. */
extern void (*nat_stage_hook)(u32 n64, u32 words);
__attribute__((weak)) void (*nat_stage_hook)(u32 n64, u32 words) = 0;

/* the opposite direction: a local the original kept in its frame, written into the frame words before a replayed call, so that the words the
 * callee leaves as they were (the recorded effect lists only words it changed) hold the value the original's frame held at that point */
static inline void nat_stage_f32v(u32 n64, const f32 *src, int n)
{
    for (int i = 0; i < n; i++) {
        u32 w;

        memcpy(&w, &src[i], 4);
        *nat_cell(n64 + 4u * (u32)i) = w;
    }
    if (nat_stage_hook)
        nat_stage_hook(n64, (u32)n);
}

/* integer words (u32) the original kept in its frame (the argument slots a replayed vsprintf walks) */
static inline void nat_stage_u32v(u32 n64, const u32 *src, int n)
{
    for (int i = 0; i < n; i++)
        *nat_cell(n64 + 4u * (u32)i) = src[i];
    if (nat_stage_hook && n > 0)
        nat_stage_hook(n64, (u32)n);
}
#define NAT_STAGE_U32V(addr, local, n) do { if (NAT_HARNESS()) nat_stage_u32v((addr), (local), (n)); } while (0)

/* a byte buffer the original kept in its frame (a string handed to a replayed callee), written into the frame words big-endian */
static inline void nat_stage_bytes(u32 n64, const u8 *src, int n)
{
    for (int i = 0; i < n; i++) {
        u32 a = n64 + (u32)i;
        u32 *cell = nat_cell(a & ~3u);
        u32 sh = 24u - 8u * (a & 3u);

        *cell = (*cell & ~(0xFFu << sh)) | ((u32)src[i] << sh);
    }
    if (nat_stage_hook)
        nat_stage_hook(n64 & ~3u, (u32)((n + 3 + (int)(n64 & 3u)) / 4));
}

/* the bytes the original's frame held at entry (a buffer it never initialised: a callee that writes the buffer in part reads the rest back, and the harness compares
 * that word with the recording). A local array of the converted function starts from them under the harness; in the end state it is plain uninitialised stack. */
static inline void nat_load_bytes(u32 n64, u8 *dst, int n)
{
    for (int i = 0; i < n; i++) {
        u32 a = n64 + (u32)i;

        dst[i] = (u8)(*nat_cell(a & ~3u) >> (24u - 8u * (a & 3u)));
    }
}
#define NAT_LOAD_BYTES(addr, local, n) do { if (NAT_HARNESS()) nat_load_bytes((addr), (local), (n)); } while (0)

#define NAT_STAGE_BYTES(addr, local, n) do { if (NAT_HARNESS()) nat_stage_bytes((addr), (local), (n)); } while (0)

/* stage a local that is an input of the replayed call that follows (n floats at frame word addr): the harness then checks it against the words
 * the original's callee read */
#define NAT_STAGE_F32V(addr, local, n) do { if (NAT_HARNESS()) nat_stage_f32v((addr), (local), (n)); } while (0)

static inline void nat_local_f32v(u32 n64, f32 *dst, int n)
{
    for (int i = 0; i < n; i++)
        dst[i] = nat_local_f32(n64 + 4u * (u32)i);
}

/* n halfwords (s16, big-endian within the frame words) that a replayed callee wrote at frame address n64 */
static inline void nat_local_s16v(u32 n64, s16 *dst, int n)
{
    for (int i = 0; i < n; i++) {
        u32 a = n64 + 2u * (u32)i;

        dst[i] = (s16)(*nat_cell(a & ~3u) >> ((a & 2u) ? 0 : 16));
    }
}
#endif
