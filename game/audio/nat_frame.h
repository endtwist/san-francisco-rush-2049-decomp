/*
 * nat_frame.h -- the address of a local buffer, for a callee that still takes an N64 address (included after native/types.h and
 * native/nat.h).
 *
 * A converted function that hands a local buffer to a function that is not converted yet cannot pass a host pointer: the callee
 * works on emulated memory. The call goes through the registry (pp_call) with the address of a word of the emulated stack, which
 * is how the diffcheck harness sees such a call (a shadow-stack address only has to be a stack address). The callee's writes
 * into that buffer are not state and not replayed, so a function may use this only where it does not read back what the callee
 * wrote. It disappears with the callee's own conversion (the callee then takes the local).
 */
#ifndef NAT_FRAME_H
#define NAT_FRAME_H

#define NAT_FRAME_BUF() nat_map_n64(nat_cell(0x80800F00u))

#endif
