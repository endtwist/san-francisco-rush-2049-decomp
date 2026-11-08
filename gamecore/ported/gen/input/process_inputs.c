/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : process_inputs
 *   ROM addr : 0x800C997C   size: 356 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/process_inputs.c (byte-matched; lock src/blob/process_inputs.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/process_inputs.c (see docs/058). */
#include "pp_rt.h"

void pp_process_inputs(void);

/* process_inputs @ 0x800C997C: mechanically ported by port.py */
void pp_process_inputs(void)
{
    {
        s32 player;
        u32 record;
        pp_call_v(0x800C95DCu, "", "controller_poll", 0);
        for ((player = (s32)(0)); (player < 4); (player++))
            {
                (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                if (((((s32)(pp_ld_u8((record + 1 /*Player76.selector*/)))) == 5) || (player >= ((s32)(pp_ld_s16(0x8014A108u))))))
                    {
                        pp_st_u32((record + 8 /*Player76.current*/), ((u32)(0)));
                        pp_st_u32((record + 4 /*Player76.previous*/), ((u32)(0)));
                        pp_st_u32((record + 12 /*Player76.pressed*/), ((u32)(0)));
                        pp_st_f32((record + 16 /*Player76.horizontal*/), 0x0.0p+0f);
                        pp_st_f32((record + 20 /*Player76.vertical*/), 0x0.0p+0f);
                    }
                else
                    {
                        pp_st_u32((record + 8 /*Player76.current*/), pp_ld_u32((0x80156978u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 4u)));
                        pp_st_u32((record + 4 /*Player76.previous*/), pp_ld_u32((0x80156998u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 4u)));
                        pp_st_u32((record + 12 /*Player76.pressed*/), pp_ld_u32((0x80143A00u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 4u)));
                        pp_st_f32((record + 16 /*Player76.horizontal*/), pp_ld_f32(((0x80156958u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 8u) + 0 /*Axes8.horizontal*/)));
                        pp_st_f32((record + 20 /*Player76.vertical*/), pp_ld_f32(((0x80156958u + (u32)(pp_ld_u8((record + 1 /*Player76.selector*/))) * 8u) + 4 /*Axes8.vertical*/)));
                    }
            }
    }
}

PPRet pp_thunk_process_inputs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_process_inputs();
    return r;
}
const PPPortInfo pp_info_process_inputs = { "process_inputs", 0x800C997Cu, "", 'v', 32, pp_thunk_process_inputs, 'g' };
