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

/* A converted function that passes a value through a frame slot to a callee that is not converted yet (the callee reads or
 * writes the slot: an in-place conversion, an out parameter, a record the callee takes by address) uses the cell of the very
 * word the unconverted port's frame would have had: PP_FRAME(size) puts the frame at (pp_sp - size) & ~7, and a slot is at
 * `off` from it. The harness answers the call from the recording, whose argument is that stack address and whose changed words
 * are those of that frame, so the callee's result is read back from the same cell. The slot's value is the game word (big-endian
 * as the game reads a u32). It disappears with the callee's own conversion (the callee then takes the local). */
#define NAT_FRAME_SLOT(size, off) nat_cell((((pp_sp) - (u32)(size)) & ~7u) + (u32)(off))

/* A halfword store into a word of the state or of the caller's emulated frame (the thunk of a converted function that takes the
 * address of a u16 result). `n64` is halfword aligned; the word is the game's u32 (big-endian: the even halfword is the high half). */
static inline void nat_store_u16(u32 n64, u16 v)
{
    u32 base = n64 & ~3u;
    int stack = (n64 & 0x1FFFFFFFu) >= 0x800000u;
    u32 word = stack ? *nat_cell(base) : nat_peek_u32(base);
    word = (n64 & 2u) ? ((word & 0xFFFF0000u) | v) : ((word & 0xFFFFu) | ((u32)v << 16));
    if (stack)
        *nat_cell(base) = word;
    else
        nat_poke_u32(base, word);
}

#endif
