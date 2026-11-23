/*
 * circuit_code_build — packs a circuit session into the bit stream.
 *
 * Starts an 86-bit code stream (pp_code_bits_begin(86, 14)) and writes the
 * current player's circuit session fields into it: the bytes at session
 * offsets +8 (3 bits), +5 (1 bit), +9 (5 bits), the word at +12 (20 bits)
 * and the byte at +7 (3 bits), then the 9-bit score of each of the six
 * entries of the ranking table at 0x80154450. The session is found through
 * the player's handle (player table 0x8014A118, current player byte
 * 0x801543D4). Beforehand it calls circuit_session_rebuild and decrements the
 * s8 at 0x80154628; afterwards it passes arg0 to code_string_encode.
 *
 * ROM: 0x800F42C8 (240 bytes)
 * Native: the player's profile is the ProfileOwner chain of native/profile_types.h that the thunk builds from players[current].handle_48 (the original
 * indexed the table of four with the current-player byte unchecked: a byte past 3 is a fault); the session block is NlProfile.session (b8, b5, b9, w12, b7), the six
 * ranking entries are gShadowTextureId[k].h2; the bit writers and the string encoder (pp_code_string_encode, which gets the output buffer) are called directly.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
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

PPRet pp_thunk_circuit_code_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_code_build((u8 *)nat_ptr(a[0].v.i), nat_profile_owner_view(nat_map_n64(NAT_AT(players, unk_801543D4).handle_48)));
    return r;
}
const PPPortInfo pp_info_circuit_code_build = { "circuit_code_build", 0x800F42C8u, "i", 'v', 32, pp_thunk_circuit_code_build, 'g' };
