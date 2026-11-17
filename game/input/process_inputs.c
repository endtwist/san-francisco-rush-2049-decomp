/*
 * process_inputs — copies each local player's pad state into the player records.
 *
 * Calls controller_poll, then for each of the four player records (0x8014A118, 76 bytes each) copies the pad's current
 * buttons, previous buttons, newly pressed buttons and the two stick axes from the pad word tables
 * (0x80156978, 0x80156998, 0x80143A00, 0x80156958) selected by the record's port byte (+1). Records whose port is 5
 * (no pad) or whose index is at or beyond num_humans (0x8014A108) get zeros.
 *
 * ROM: 0x800C997C (356 bytes)
 */
#include "pp_rt.h"

void pp_process_inputs(void);

void pp_process_inputs(void)
{
    {
        s32 player;
        u32 record;
        pp_call_v(0x800C95DCu, "", "controller_poll", 0);
        for (player = 0; player < 4; player++)
            {
                record = 0x8014A118u + (u32)player * 76u;
                if (pp_ld_u8(record + 1 /*Player76.selector*/) == 5 || player >= pp_ld_s16(0x8014A108u))
                    {
                        pp_st_u32(record + 8 /*Player76.current*/, 0);
                        pp_st_u32(record + 4 /*Player76.previous*/, 0);
                        pp_st_u32(record + 12 /*Player76.pressed*/, 0);
                        pp_st_f32(record + 16 /*Player76.horizontal*/, 0.0f);
                        pp_st_f32(record + 20 /*Player76.vertical*/, 0.0f);
                    }
                else
                    {
                        pp_st_u32(record + 8 /*Player76.current*/, pp_ld_u32(0x80156978u + pp_ld_u8(record + 1 /*Player76.selector*/) * 4u));
                        pp_st_u32(record + 4 /*Player76.previous*/, pp_ld_u32(0x80156998u + pp_ld_u8(record + 1 /*Player76.selector*/) * 4u));
                        pp_st_u32(record + 12 /*Player76.pressed*/, pp_ld_u32(0x80143A00u + pp_ld_u8(record + 1 /*Player76.selector*/) * 4u));
                        pp_st_f32(record + 16 /*Player76.horizontal*/, pp_ld_f32(0x80156958u + pp_ld_u8(record + 1 /*Player76.selector*/) * 8u + 0 /*Axes8.horizontal*/));
                        pp_st_f32(record + 20 /*Player76.vertical*/, pp_ld_f32(0x80156958u + pp_ld_u8(record + 1 /*Player76.selector*/) * 8u + 4 /*Axes8.vertical*/));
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
