/*
 * hw_voices_alloc — MusyX hardware layer: allocates the voice records and
 * the frame command buffers.
 *
 * Allocates `count` 104-byte voice records (0x80038294), each marked
 * inactive with the changed flag clear and bit index 255. Works out how many
 * 2576-byte command blocks a frame needs from the rate (frame length depends
 * on the 0x80038290 flag), allocates two such buffers (0x800382D8,
 * 0x800382DC) with their block counters cleared, and a 664-byte work area
 * (0x800382E4) that is zeroed and written back.
 *
 * ROM: 0x80011104 (840 bytes)
 */
#include "pp_rt.h"

void pp_hw_voices_alloc(u16 count, u32 frequency);

void pp_hw_voices_alloc(u16 count, u32 frequency)
{
    {
        u16 i;
        pp_st_u16(0x8003829Cu, count);
        pp_st_u32(0x80038298u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(pp_ld_u16(0x8003829Cu) * 104u), pp_ai(0)));
        pp_st_u32(0x80038294u, pp_ld_u32(0x80038298u));
        pp_st_u8(0x8003829Eu, 0);
        for (i = 0; i < pp_ld_u16(0x8003829Cu); i++)
            {
                pp_st_u8(pp_ld_u32(0x80038298u) + i * 104u + 0 /*AudioState.active*/, 0);
                pp_st_u8(pp_ld_u32(0x80038298u) + i * 104u + 97 /*AudioState.changed*/, 0);
                pp_st_u8(pp_ld_u32(0x80038298u) + i * 104u + 96 /*AudioState.bit_index*/, 255);
            }
        if (pp_ld_u8(0x80038290u) == 0)
            {
                pp_st_u16(0x800382CEu, (u16)(pp_f2i_u32((((f32)frequency / 5.0e1f) / 192.0f) * pp_ld_f32(0x8002D8B8u)) + 1));
            }
        else
            {
                pp_st_u16(0x800382CEu, (u16)(pp_f2i_u32((((f32)frequency / 25.0f) / 192.0f) * pp_ld_f32(0x8002D8BCu)) + 1));
            }
        pp_st_u32(0x800382D8u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(pp_ld_u16(0x800382CEu) * 2576u), pp_ai(0)));
        pp_st_u32(0x800382DCu, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(pp_ld_u16(0x800382CEu) * 2576u), pp_ai(0)));
        pp_st_u16(0x800382E0u + 1 * 2u, 0);
        pp_st_u16(0x800382E0u + 0 * 2u, 0);
        pp_st_u32(0x800382E4u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(664), pp_ai(0)));
        pp_call_v(0x80008590u, "ii", "func_80008590", 2, pp_ai(pp_ld_u32(0x800382E4u)), pp_ai(664));
        pp_call_v(0x80007CA0u, "ii", "func_80007CA0", 2, pp_ai(pp_ld_u32(0x800382E4u)), pp_ai(664));
    }
}

PPRet pp_thunk_hw_voices_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voices_alloc((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voices_alloc = { "hw_voices_alloc", 0x80011104u, "ii", 'v', 32, pp_thunk_hw_voices_alloc, 'g' };
