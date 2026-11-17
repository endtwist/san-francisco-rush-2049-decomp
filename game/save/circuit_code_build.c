/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : circuit_code_build
 *   ROM addr : 0x800F42C8   size: 240 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F42C8.c (byte-matched; lock src/blob/func_800F42C8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/circuit_code_build.c (see docs/058). */
#include "pp_rt.h"

void pp_circuit_code_build(s32 arg0);

/* circuit_code_build @ 0x800F42C8: mechanically ported by port.py */
void pp_circuit_code_build(s32 arg0)
{
    {
        u32 var_s0;
        u32 new_var3;
        u32 new_var2;
        u32 temp_s0;
        s32 new_var;
        temp_s0 = (u32)(pp_ld_s32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 76) * 1u)) + 44 * 1u)) + 1780);
        pp_call_v(0x800F34D8u, "", "net_session_update", 0);
        do
            {
                pp_st_s8(0x80154628u, (s8)(pp_ld_s8(0x80154628u) - 1));
                (s32)pp_call_i(0x800DC628u, "ii", "code_bits_begin", 2, pp_ai(86u), pp_ai(14u));
                (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai((u32)pp_ld_s8(temp_s0 + 8 * 1u)), pp_ai(3u));
                new_var3 = temp_s0 + 5 * 1u;
                (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai(pp_ld_u8(new_var3)), pp_ai(1u));
                (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai((u32)pp_ld_s8(temp_s0 - (u32)-9 * 1u)), pp_ai(5u));
                (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai(pp_ld_u32(temp_s0 + 12 * 1u)), pp_ai(20u));
                (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai(pp_ld_u8(temp_s0 + 7 * 1u)), pp_ai(3u));
                var_s0 = 0x80154450u;
                do
                    {
                        (s32)pp_call_i(0x800DC1ACu, "ii", "code_bits_write", 2, pp_ai(pp_ld_u16(var_s0 + 2 * 1u)), pp_ai(9u));
                        var_s0 += 76 * 1u;
                    }
                while (var_s0 != 0x80154618u);
                pp_call_v(0x800DC3F8u, "i", "tournament_trophy_award", 1, pp_ai((u32)arg0));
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
