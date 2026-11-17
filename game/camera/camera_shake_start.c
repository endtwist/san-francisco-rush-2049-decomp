/*
 * camera_shake_start — prepares the track's texture animation tables.
 *
 * Skipped when HUD flag 8 of 0x801174B4 is set without 0x80156994. For the
 * scroll and palette rows of the current track (20-byte rows at
 * 0x8011A840[track]) it sets each timer to 1/30 and resolves the row's resource
 * (a texture for kinds 9 and up, otherwise a bank). For the flipbook sequences
 * (0x8011A31C[track], 20 bytes each) it resolves each item's texture, stores its
 * image or display list in the item's output, and resets the sequence timer
 * and frame counters.
 *
 * ROM: 0x800BDAA8 (744 bytes)
 */
#include "pp_rt.h"

void pp_camera_shake_start(void);

/* camera_shake_start @ 0x800BDAA8 */
void pp_camera_shake_start(void)
{
    PP_FRAME(_fp, 8);
    {
        u32 row;
        u32 sequence;
        u32 resource;
        s32 i;
        s32 unused1;
        s32 unused2;
        if ((pp_ld_u32(0x801174B4u) & 8) && !pp_ld_s8(0x80156994u))
            return;
        row = pp_ld_u32(0x8011A840u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        if (!row)
            goto second;
        while (pp_ld_u32(row + 0 /*Row20.name*/))
            {
                pp_st_f32(row + 12 /*Row20.time*/, 0.0333333f);
                if (pp_ld_s8(row + 9 /*Row20.kind*/) >= 9)
                    pp_st_u32(row + 16 /*Row20.data*/, pp_ld_u32(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(row + 0 /*Row20.name*/)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)) + 24 /*Resource32.data*/));
                else
                    {
                        resource = pp_call_i(0x800B0F68u, "iiiii", "sound_bank_load", 5, pp_ai(pp_ld_u32(row + 0 /*Row20.name*/)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                        if (resource)
                            pp_st_u32(row + 16 /*Row20.data*/, pp_ld_u32(resource + 20 /*Resource32.bank*/));
                    }
                ({ u32 _o = row; row += 20u; _o; });
            }
second:
        if (pp_ld_s8(0x80114650u))
            return;
        sequence = pp_ld_u32(0x8011A31Cu + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        if (!sequence)
            return;
        while (pp_ld_s16(sequence + 0 /*Sequence20.count*/))
            {
                for (i = 0; i < pp_ld_s16(sequence + 0 /*Sequence20.count*/); i++)
                    {
                        if (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6)
                            {
                                pp_st_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 4 /*Item12.resource*/, pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 0 /*Item12.name*/)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                            }
                        else
                            if (!pp_ld_s8(0x80156994u) && pp_ld_s8(0x8014978Cu) >= 0 && pp_ld_s8(0x8014978Cu) < 6 && pp_ld_u32(sequence + 16 /*Sequence20.items*/) != 0x8011905Cu)
                                {
                                    pp_st_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 4 /*Item12.resource*/, pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 0 /*Item12.name*/)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                                }
                            else
                                continue;
                        resource = pp_ld_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 4 /*Item12.resource*/);
                        if (pp_ld_u32(resource + 28 /*Resource32.flags*/) & 134217728)
                            pp_st_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 8 /*Item12.output*/, pp_ld_u32(resource + 24 /*Resource32.data*/));
                        else
                            pp_st_u32(pp_ld_u32(sequence + 16 /*Sequence20.items*/) + (u32)i * 12u + 8 /*Item12.output*/, pp_call_i(0x800BDA24u, "i", "tex_dl_image_get", 1, pp_ai(pp_ld_u32(resource + 24 /*Resource32.data*/))));
                        pp_st_f32(sequence + 8 /*Sequence20.time*/, pp_ld_f32(sequence + 12 /*Sequence20.default_time*/));
                        pp_st_s16(sequence + 6 /*Sequence20.current*/, pp_ld_s16(sequence + 2 /*Sequence20.maximum*/));
                    }
                ({ u32 _o = sequence; sequence += 20u; _o; });
            }
    }
}

PPRet pp_thunk_camera_shake_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_shake_start();
    return r;
}
const PPPortInfo pp_info_camera_shake_start = { "camera_shake_start", 0x800BDAA8u, "", 'v', 32, pp_thunk_camera_shake_start, 'g' };
