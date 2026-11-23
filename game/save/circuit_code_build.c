/*
 * circuit_code_build — builds the circuit code string of the current player's circuit session.
 *
 * Rebuilds the session, steps the race index back by one, then writes the session's fields (b8 in 3 bits, b5 in 1, b9 in 5, w12 in
 * 20, b7 in 3) and the 9-bit score of each of the six ranking entries into an 86-bit code stream and encodes the stream into `out`.
 * `owner` is the profile chain of the current player.
 *
 * ROM: 0x800F42C8 (240 bytes)
 */
#include "native/types.h"
#include "native/profile_types.h"
#include "modes/modes.h"
s32 pp_code_bits_write(u32 value, u32 nbits);
s32 pp_code_bits_begin(u32 a, u32 b);

void pp_code_string_encode(u8 *out);

void pp_circuit_code_build(u8 *out, const ProfileOwner *owner);

void pp_circuit_code_build(u8 *out, const ProfileOwner *owner)
{
    const NlProfSession *session = &owner->object->resource->fields->session;
    s32 i;

    circuit_session_rebuild();
    circuit.race_index = (s8)(circuit.race_index - 1);
    pp_code_bits_begin(86u, 14u);
    pp_code_bits_write((u32)(s32)session->b8, 3u);
    pp_code_bits_write(session->b5, 1u);
    pp_code_bits_write((u32)(s32)session->b9, 5u);
    pp_code_bits_write(session->w12, 20u);
    pp_code_bits_write(session->b7, 3u);
    for (i = 0; i < 6; i++)
        pp_code_bits_write(gShadowTextureId[i].h2, 9u);
    pp_code_string_encode(out);
}
