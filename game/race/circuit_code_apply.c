/*
 * circuit_code_apply — decodes an entered race code, checks it and starts a race record from it.
 *
 * First it decodes the string `code` with code_string_decode (which turns the text
 * into bits and verifies its checksum; a failure returns 0), then reads its fields: 3
 * bits (an index into the limit table at 0x80111784), 1 bit, 5 bits (a multiplier that
 * must be nonzero and below four times that table entry), 20 bits, 3 bits and six
 * 9-bit values. The six values are ranked; the largest must not exceed
 * table[0] * multiplier and their sum must equal the sum of the six words of the
 * table at 0x8011176C times the multiplier, or it returns 0. On success it calls
 * race_record_begin, stores the fields in the local player's session record (profile
 * data +1780 of the player's object), copies the six values as s16 into a 12-byte row
 * of 0x80155148, calls circuit_session_rebuild and returns 1.
 *
 * ROM: 0x800FE080 (1068 bytes)
 */
#include "pp_rt.h"

s32 pp_circuit_code_apply(u32 code);

s32 pp_circuit_code_apply(u32 code)
{
    PP_FRAME(_fp, 72);
    {
        u32 obj;
        u32 session;
        s32 i;
        s32 j;
        s32 t;
        u32 wsum;
        u32 vsum;
        u32 dst;
        obj = pp_ld_u32(pp_ld_u32(0x8014A118u + (u32)(pp_ld_u8(0x801543D4u) * 76) * 1u + 72 * 1u));
        session = pp_ld_u32(pp_ld_u32(obj + 44 * 1u)) + 1780 * 1u;
        (s32)pp_call_i(0x800DC628u, "ii", "code_bits_begin", 2, pp_ai(86), pp_ai(14));
        if ((s32)pp_call_i(0x800DC248u, "i", "code_string_decode", 1, pp_ai(code)) == 0)
            {
                return 0;
            }
        (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 0), pp_ai(3));
        (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 4), pp_ai(1));
        (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 8), pp_ai(5));
        (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 12), pp_ai(20));
        (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 16), pp_ai(3));
        for (i = 0; i < 6; i++)
            {
                (s32)pp_call_i(0x800DC57Cu, "ii", "code_bits_read", 2, pp_ai(_fp + 20 + (u32)i * 4u), pp_ai(9));
            }
        if (pp_ld_u32(_fp + 8) == 0 || pp_ld_u32(_fp + 8) >= pp_ld_u32(0x80111784u + pp_ld_u32(_fp + 0) * 4u) * 4)
            {
                return 0;
            }
        for (i = 0; i < 6; i++)
            {
                pp_st_s32(_fp + 44 + (u32)i * 4u, i);
            }
        for (i = 0; i < 5; i++)
            {
                for (j = i + 1; j < 6; j++)
                    {
                        if (pp_ld_u32(_fp + 20 + (u32)pp_ld_s32(_fp + 44 + (u32)i * 4u) * 4u) < pp_ld_u32(_fp + 20 + (u32)pp_ld_s32(_fp + 44 + (u32)j * 4u) * 4u))
                            {
                                t = pp_ld_s32(_fp + 44 + (u32)i * 4u) ^ pp_ld_s32(_fp + 44 + (u32)j * 4u);
                                pp_st_s32(_fp + 44 + (u32)i * 4u, t);
                                pp_st_s32(_fp + 44 + (u32)j * 4u, pp_ld_s32(_fp + 44 + (u32)j * 4u) ^ t);
                                pp_st_s32(_fp + 44 + (u32)i * 4u, pp_ld_s32(_fp + 44 + (u32)i * 4u) ^ pp_ld_s32(_fp + 44 + (u32)j * 4u));
                            }
                    }
            }
        if (pp_ld_u32(0x8011176Cu + 0 * 4u) * pp_ld_u32(_fp + 8) < pp_ld_u32(_fp + 20 + (u32)pp_ld_s32(_fp + 44 + 0 * 4u) * 4u))
            {
                return 0;
            }
        wsum = 0;
        for (i = 0; i < 6; i++)
            {
                wsum = wsum + pp_ld_u32(0x8011176Cu + (u32)i * 4u);
            }
        vsum = 0;
        for (i = 0; i < 6; i++)
            {
                vsum = vsum + pp_ld_u32(_fp + 20 + (u32)pp_ld_s32(_fp + 44 + (u32)i * 4u) * 4u);
            }
        if (vsum != wsum * pp_ld_u32(_fp + 8))
            {
                return 0;
            }
        pp_call_v(0x800FDF88u, "i", "race_record_begin", 1, pp_ai(pp_ld_u32(_fp + 0)));
        pp_st_u8(session + 6 * 1u, 1);
        pp_st_u8(session + 5 * 1u, (u8)pp_ld_u32(_fp + 4));
        pp_st_u8(session + 9 * 1u, (u8)pp_ld_u32(_fp + 8));
        pp_st_u8(0x80155140u + pp_ld_u8(0x8014A118u + (u32)(pp_ld_u8(0x801543D4u) * 76 + 1) * 1u) * 1u, (u8)pp_ld_u32(_fp + 8));
        pp_st_u32(session + 12 * 1u, pp_ld_u32(_fp + 12));
        pp_st_u8(session + 7 * 1u, (u8)pp_ld_u32(_fp + 16));
        dst = 0x80155148u + (u32)(pp_ld_u8(0x8014A118u + (u32)(pp_ld_u8(0x801543D4u) * 76 + 1) * 1u) * 12) * 1u;
        for (i = 0; i < 6; i++)
            {
                pp_st_s16(dst + (u32)i * 2u, (s16)pp_ld_u32(_fp + 20 + (u32)i * 4u));
            }
        pp_call_v(0x800F34D8u, "", "circuit_session_rebuild", 0);
        return 1;
    }
}

PPRet pp_thunk_circuit_code_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_circuit_code_apply(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_circuit_code_apply = { "circuit_code_apply", 0x800FE080u, "i", 'i', 32, pp_thunk_circuit_code_apply, 'g' };
