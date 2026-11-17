/*
 * car_model_slot_init — resets a car slot record and gives it a data
 * buffer.
 *
 * Clears the 24-byte slot at 0x8013FEE0 + 24 * index (flag, active byte
 * 0, marker byte 0xFF, value 0x8000) and fills its data pointer (+20).
 * With a non-zero data pointer, that is used. Otherwise, when the
 * free-memory query (ROM 0x800BAF98) reports less than 512, the slot
 * shares the buffer of the first earlier slot with the same car kind
 * (table 0x80153E88, byte +1) and copies that slot's three payload bytes;
 * when it reports 512 or more, allocates a new 512-byte block from the
 * heap.
 *
 * ROM: 0x800BB02C (276 bytes)
 */
#include "pp_rt.h"

void pp_car_model_slot_init(s32 index, s32 kind, u32 data);

void pp_car_model_slot_init(s32 index, s32 kind, u32 data)
{
    {
        s32 i;
        pp_st_u8(0x8013FEE0u + (u32)index * 24u + 0 /*Slot24.flag*/, 0);
        pp_st_u8(0x8013FEE0u + (u32)index * 24u + 16 /*Slot24.active*/, 0);
        pp_st_u8(0x8013FEE0u + (u32)index * 24u + 17 /*Slot24.marker*/, 255);
        pp_st_u16(0x8013FEE0u + (u32)index * 24u + 18 /*Slot24.value*/, 32768);
        if (data != 0)
            {
                pp_st_u32(0x8013FEE0u + (u32)index * 24u + 20 /*Slot24.data*/, data);
            }
        else
            if (pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0)) < 512)
                {
                    for (i = 0; i < index; i++)
                        {
                            if (kind == pp_ld_u8(0x80153E88u + (u32)i * 8u + 1 /*Link.kind*/))
                                {
                                    pp_st_u32(0x8013FEE0u + (u32)index * 24u + 20 /*Slot24.data*/, pp_ld_u32(0x8013FEE0u + (u32)i * 24u + 20 /*Slot24.data*/));
                                    pp_st_u8(0x80153E88u + (u32)index * 8u + 2 /*Link.payload*/ + 0 * 1u, pp_ld_u8(0x80153E88u + (u32)i * 8u + 2 /*Link.payload*/ + 0 * 1u));
                                    pp_st_u8(0x80153E88u + (u32)index * 8u + 2 /*Link.payload*/ + 1 * 1u, pp_ld_u8(0x80153E88u + (u32)i * 8u + 2 /*Link.payload*/ + 1 * 1u));
                                    pp_st_u8(0x80153E88u + (u32)index * 8u + 2 /*Link.payload*/ + 2 * 1u, pp_ld_u8(0x80153E88u + (u32)i * 8u + 2 /*Link.payload*/ + 2 * 1u));
                                    break;
                                }
                        }
                    if (i == index)
                        {
                        }
                }
            else
                {
                    pp_st_u32(0x8013FEE0u + (u32)index * 24u + 20 /*Slot24.data*/, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai(512)));
                }
    }
}

PPRet pp_thunk_car_model_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_slot_init((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_slot_init = { "car_model_slot_init", 0x800BB02Cu, "iii", 'v', 32, pp_thunk_car_model_slot_init, 'g' };
