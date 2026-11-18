/*
 * circuit_code_build — packs a circuit session into the bit stream.
 *
 * Starts an 86-bit code stream (code_bits_begin(86, 14)) and writes the
 * current player's circuit session fields into it: the bytes at session
 * offsets +8 (3 bits), +5 (1 bit), +9 (5 bits), the word at +12 (20 bits)
 * and the byte at +7 (3 bits), then the 9-bit score of each of the six
 * entries of the ranking table at 0x80154450. The session is found through
 * the player's handle (player table 0x8014A118, current player byte
 * 0x801543D4). Beforehand it calls circuit_session_rebuild and decrements the
 * s8 at 0x80154628; afterwards it passes arg0 to code_string_encode.
 *
 * ROM: 0x800F42C8 (240 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_circuit_code_build(s32 arg0);

void pp_circuit_code_build(s32 arg0)
{
    {
        u32 var_s0;
        u32 new_var3;
        u32 new_var2;
        u32 temp_s0;
        s32 new_var;
        temp_s0 = (u32)(pp_ld_s32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 76) * 1u)) + 44 * 1u)) + 1780);
        circuit_session_rebuild();
        do
            {
                ST(g_circuit.race_index, (s8)(LD(g_circuit.race_index) - 1));
                code_bits_begin(86u, 14u);
                code_bits_write(pp_ld_s8(temp_s0 + 8 * 1u), 3u);
                new_var3 = temp_s0 + 5 * 1u;
                code_bits_write(pp_ld_u8(new_var3), 1u);
                code_bits_write(pp_ld_s8(temp_s0 - (u32)-9 * 1u), 5u);
                code_bits_write(pp_ld_u32(temp_s0 + 12 * 1u), 20u);
                code_bits_write(pp_ld_u8(temp_s0 + 7 * 1u), 3u);
                var_s0 = 0x80154450u;
                do
                    {
                        code_bits_write(pp_ld_u16(var_s0 + 2 * 1u), 9u);
                        var_s0 += 76 * 1u;
                    }
                while (var_s0 != 0x80154618u);
                code_string_encode(arg0);
            }
        while (0);
    }
}

PPRet pp_thunk_circuit_code_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_code_build((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_circuit_code_build = { "circuit_code_build", 0x800F42C8u, "i", 'v', 32, pp_thunk_circuit_code_build, 'g' };
