/*
 * tools/native/targeted/b9_modff_replay.c -- diffcheck support for the native tanf (batch B9).
 *
 * The native tanf calls modff directly (`nat_modff(x, &integer_part)`, the converted signature). diffcheck replays a function's callees
 * from the recording instead of running them, and the recording holds the two modff calls the unconverted tanf made on its own emulated
 * frame (out-parameters at frame + 4, then frame + 0, the frame being the 8 bytes below the entry stack pointer). Link this file
 * with `diffcheck --extra tools/native/targeted/b9_modff_replay.c` for tanf: its nat_modff makes those two registry calls with the
 * recorded stack addresses, takes the callee's effect on the stack word from the replay and hands it back through the pointer.
 * It is never part of game/.
 */
#include "pp_rt.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "rom_calls.h"

f32 nat_modff(f32 input, f32 *ip);

f32 nat_modff(f32 input, f32 *ip)
{
    static unsigned calls;
    u32 address = pp_sp - ((calls++ & 1) ? 8u : 4u);   /* first call: frame + 4, second: frame + 0 (frame = entry sp - 8) */
    f32 fraction = rom_modff(input, address);
    *ip = nb_get_f32(address);
    return fraction;
}
