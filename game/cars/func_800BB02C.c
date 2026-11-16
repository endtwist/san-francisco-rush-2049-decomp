/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BB02C
 *   ROM addr : 0x800BB02C   size: 276 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800BB02C.c (byte-matched; lock src/blob/func_800BB02C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BB02C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BB02C(s32 index, s32 kind, u32 data);

/* func_800BB02C @ 0x800BB02C: mechanically ported by port.py */
void pp_func_800BB02C(s32 index, s32 kind, u32 data)
{
    {
        s32 i;
        pp_st_u8(((0x8013FEE0u + (u32)(index) * 24u) + 0 /*Slot24.flag*/), ((u8)(0)));
        pp_st_u8(((0x8013FEE0u + (u32)(index) * 24u) + 16 /*Slot24.active*/), ((u8)(0)));
        pp_st_u8(((0x8013FEE0u + (u32)(index) * 24u) + 17 /*Slot24.marker*/), ((u8)(255)));
        pp_st_u16(((0x8013FEE0u + (u32)(index) * 24u) + 18 /*Slot24.value*/), ((u16)(32768)));
        if ((data != ((u32)(0))))
            {
                pp_st_u32(((0x8013FEE0u + (u32)(index) * 24u) + 20 /*Slot24.data*/), data);
            }
        else
            if ((pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai((u32)(((u32)(0))))) < ((u32)(512))))
                {
                    for ((i = (s32)(0)); (i < index); (i++))
                        {
                            if ((kind == ((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 1 /*Link.kind*/))))))
                                {
                                    pp_st_u32(((0x8013FEE0u + (u32)(index) * 24u) + 20 /*Slot24.data*/), pp_ld_u32(((0x8013FEE0u + (u32)(i) * 24u) + 20 /*Slot24.data*/)));
                                    pp_st_u8((((0x80153E88u + (u32)(index) * 8u) + 2 /*Link.payload*/) + (u32)(0) * 1u), pp_ld_u8((((0x80153E88u + (u32)(i) * 8u) + 2 /*Link.payload*/) + (u32)(0) * 1u)));
                                    pp_st_u8((((0x80153E88u + (u32)(index) * 8u) + 2 /*Link.payload*/) + (u32)(1) * 1u), pp_ld_u8((((0x80153E88u + (u32)(i) * 8u) + 2 /*Link.payload*/) + (u32)(1) * 1u)));
                                    pp_st_u8((((0x80153E88u + (u32)(index) * 8u) + 2 /*Link.payload*/) + (u32)(2) * 1u), pp_ld_u8((((0x80153E88u + (u32)(i) * 8u) + 2 /*Link.payload*/) + (u32)(2) * 1u)));
                                    break;
                                }
                        }
                    if ((i == index))
                        {
                        }
                }
            else
                {
                    pp_st_u32(((0x8013FEE0u + (u32)(index) * 24u) + 20 /*Slot24.data*/), pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(512))));
                }
    }
}

PPRet pp_thunk_func_800BB02C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BB02C((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BB02C = { "func_800BB02C", 0x800BB02Cu, "iii", 'v', 32, pp_thunk_func_800BB02C, 'g' };
