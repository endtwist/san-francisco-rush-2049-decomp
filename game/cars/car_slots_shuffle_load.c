/*
 * car_slots_shuffle_load — chooses and loads the car models for the 13
 * race slots.
 *
 * With force non-zero, only calls fe_car_slots_reset (overlay ROM
 * 0x8039156C) and returns. Otherwise walks the 13 slots (table
 * 0x80153E88, 8 bytes each; model ids at 0x80142B08). For a slot below 6
 * with debug_flags bit 3 set or vehicle mode 1, it picks a random car model
 * (LCG on seed 0x8011735C) that no earlier slot has, copies the type, tune
 * and variant from the model tables, and loads the model resource (88 +
 * model, res_slot_find / res_request) if enough memory is free (ROM
 * 0x800BAF98 against the archive size + 512), trying following models
 * otherwise and, if none fits, reusing one already chosen. For slots
 * below 6 in vehicle mode 2 it loads the slot's own model in the same way.
 * Each loaded slot is set up with car_model_slot_init; every other slot
 * copies the first slot's model and handle.
 *
 * ROM: 0x800BB140 (1372 bytes)
 */
#include "pp_rt.h"

void pp_car_slots_shuffle_load(s32 force);

void pp_car_slots_shuffle_load(s32 force)
{
    {
        u32 selected;
        u32 all;
        u32 archive;
        u32 output;
        s32 i;
        s32 scan;
        s32 loaded;
        s32 choice;
        u32 available;
        f32 range;
        if (force)
            {
                pp_call_v(0x8039156Cu, "i", "fe_car_slots_reset", 1, pp_ai((u32)force));
                return;
            }
        all = 0x80153E88u;
        selected = all;
        archive = 0x8002E580u;
        output = 0x80142B08u;
        loaded = 0;
        for (i = 0; i < 13; i++, ({ u32 _o = selected; selected += 8u; _o; }), ({ u32 _o = output; output += 2u; _o; }))
            {
                if (i < 6 && ((pp_ld_u32(0x801174B4u) & 8) || pp_ld_s8(0x8014A250u + (u32)i * 2056u + 1996 /*Vehicle2056.mode*/) == 1))
                    {
                        do
                            {
                                pp_st_u8(selected + 1 /*Selection8.model*/, (u8)pp_f2i_u32(((f32)((pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * 13.0f) / 32768.0f));
                                for (scan = 0; scan < i; scan++)
                                    if (pp_ld_u8(selected + 1 /*Selection8.model*/) == pp_ld_u8(all + (u32)scan * 8u + 1 /*Selection8.model*/))
                                        break;
                            }
                        while (scan != i);
                        pp_st_s8(selected + 2 /*Selection8.type*/, pp_ld_s8(0x80111604u + pp_ld_u8(selected + 1 /*Selection8.model*/) * 1u));
                        pp_st_s8(selected + 3 /*Selection8.tune*/, pp_ld_s8(0x80111648u + pp_ld_u8(selected + 1 /*Selection8.model*/) * 1u));
                        pp_st_s8(selected + 4 /*Selection8.variant*/, pp_ld_s8(0x8011168Cu + pp_ld_u8(selected + 1 /*Selection8.model*/) * 1u));
                        available = pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0));
                        scan = 0;
                        if (available < pp_ld_u32(archive + 352 /*Archive404.bytes*/ + pp_ld_u8(selected + 1 /*Selection8.model*/) * 4u) + 512)
                            {
                                do
                                    {
                                        if ((s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)(pp_ld_u8(selected + 1 /*Selection8.model*/) + 88)), pp_ai((u32)-1)) < 0)
                                            {
                                                available = pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0));
                                                if (available >= pp_ld_u32(archive + 352 /*Archive404.bytes*/ + pp_ld_u8(selected + 1 /*Selection8.model*/) * 4u) + 512)
                                                    goto human_load;
                                            }
                                        scan++;
                                        pp_st_u8(selected + 1 /*Selection8.model*/, (u8)pp_rem_s32(pp_ld_u8(selected + 1 /*Selection8.model*/) + 1, 13));
                                    }
                                while (scan < 13);
                                scan = 0;
                                do
                                    {
                                        available = pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0));
                                        scan++;
                                        if (available >= pp_ld_u32(archive + 352 /*Archive404.bytes*/ + pp_ld_u8(selected + 1 /*Selection8.model*/) * 4u) + 512)
                                            goto human_load;
                                        pp_st_u8(selected + 1 /*Selection8.model*/, (u8)pp_rem_s32(pp_ld_u8(selected + 1 /*Selection8.model*/) + 1, 13));
                                    }
                                while (scan != 13);
                                range = (f32)loaded;
                                do
                                    {
                                        choice = pp_f2i_s32(((f32)((pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345) >> 16) & 32767) * range) / 32768.0f);
                                    }
                                while (pp_ld_s16(0x8014A108u) < loaded && pp_ld_u8(all + (u32)choice * 8u + 1 /*Selection8.model*/) >= 13);
                                pp_st_u8(selected + 1 /*Selection8.model*/, pp_ld_u8(all + (u32)choice * 8u + 1 /*Selection8.model*/));
                                pp_st_s16(output, pp_ld_s16(0x80142B08u + (u32)choice * 2u));
                                goto human_setup;
                            }
human_load:
                        pp_st_s16(output, (s16)(s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_u8(selected + 1 /*Selection8.model*/) + 88)), pp_ai(1), pp_ai(0), pp_ai(0), pp_ai(0)));
                        loaded++;
human_setup:
                        pp_call_v(0x800BB02Cu, "iii", "car_model_slot_init", 3, pp_ai((u32)i), pp_ai((u32)(s32)pp_ld_u8(selected + 1 /*Selection8.model*/)), pp_ai(0));
                        continue;
                    }
                if (i < 6 && pp_ld_s8(0x8014A250u + (u32)i * 2056u + 1996 /*Vehicle2056.mode*/) == 2)
                    {
                        available = pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0));
                        if (available < pp_ld_u32(archive + 352 /*Archive404.bytes*/ + pp_ld_u8(selected + 1 /*Selection8.model*/) * 4u) + 512)
                            {
                                for (pp_st_u8(selected + 1 /*Selection8.model*/, 0); pp_ld_u8(selected + 1 /*Selection8.model*/) < 13; pp_st_u8(selected + 1 /*Selection8.model*/, (u8)(pp_ld_u8(selected + 1 /*Selection8.model*/) + 1)))
                                    {
                                        available = pp_call_i(0x800BAF98u, "i", "audio_output_setup", 1, pp_ai(0));
                                        if (available >= pp_ld_u32(archive + 352 /*Archive404.bytes*/ + pp_ld_u8(selected + 1 /*Selection8.model*/) * 4u) + 512)
                                            goto load;
                                    }
                                pp_st_u8(selected + 1 /*Selection8.model*/, pp_ld_u8(all + 0 * 8u + 1 /*Selection8.model*/));
                                pp_st_s16(output, pp_ld_s16(0x80142B08u + 0 * 2u));
                                pp_call_v(0x800BB02Cu, "iii", "car_model_slot_init", 3, pp_ai((u32)i), pp_ai((u32)(s32)pp_ld_u8(selected + 1 /*Selection8.model*/)), pp_ai(0));
                                continue;
                            }
load:
                        pp_st_s16(output, (s16)(s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_u8(selected + 1 /*Selection8.model*/) + 88)), pp_ai(1), pp_ai(0), pp_ai(0), pp_ai(0)));
                        loaded++;
                        pp_call_v(0x800BB02Cu, "iii", "car_model_slot_init", 3, pp_ai((u32)i), pp_ai((u32)(s32)pp_ld_u8(selected + 1 /*Selection8.model*/)), pp_ai(0));
                    }
                else
                    {
                        pp_st_u8(selected + 1 /*Selection8.model*/, pp_ld_u8(all + 0 * 8u + 1 /*Selection8.model*/));
                        pp_st_s16(output, pp_ld_s16(0x80142B08u + 0 * 2u));
                    }
            }
    }
}

PPRet pp_thunk_car_slots_shuffle_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slots_shuffle_load((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slots_shuffle_load = { "car_slots_shuffle_load", 0x800BB140u, "i", 'v', 32, pp_thunk_car_slots_shuffle_load, 'g' };
