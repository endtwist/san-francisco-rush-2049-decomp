/*
 * car_models_quads_create — creates the per-car overlay primitives for the six car slots.
 *
 * For every active car (+1992 of the 2056-byte records at 0x8014A250) it calls
 * car_model_build(i, 15, 1) and car_scene_slots_init(i). Then, for each active
 * car, it fills the car's main 24-byte record (callback 0x8008D120, owner i,
 * scale from 0x801543CC) and allocates a primitive for it with prim_alloc
 * (alpha 192, group flags 1 or 15 depending on bit 256 of 0x801174B4), storing
 * the primitive's index in the record. With two or more humans and a slot
 * config byte of 6, it then takes a colour (from the table at 0x8011B558, by
 * slot or, when 0x8014A110 is 6, by the team table 0x8012E67C) and gives the car one
 * peer record per other slot j (callback 0x8008C884, target j) with its own
 * primitive; leftover peer records are cleared.
 *
 * ROM: 0x800B1B48 (992 bytes)
 */
#include "pp_rt.h"

void pp_car_models_quads_create(void);

void pp_car_models_quads_create(void)
{
    PP_FRAME(_fp, 8);
    {
        s16 i;
        s16 owner;
        s32 j;
        s32 flags;
        u32 model;
        u32 peer;
        u32 created;
        for (i = 0; i < 6; i++)
            {
                if (pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1992 /*Vehicle2056.active*/))
                    {
                        pp_call_v(0x800B15B4u, "iii", "car_model_build", 3, pp_ai((u32)i), pp_ai(15), pp_ai(1));
                        pp_call_v(0x800B0C48u, "i", "car_scene_slots_init", 1, pp_ai((u32)i));
                    }
            }
        for (i = 0; i < 6; i++)
            {
                if (!pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1992 /*Vehicle2056.active*/))
                    continue;
                model = 0x80152818u + (u32)i * 952u;
                pp_st_u32(model + 512 /*Model952.main*/ + 20 /*Record24.callback*/, 0x8008D120u);
                pp_st_s16(model + 512 /*Model952.main*/ + 8 /*Record24.owner*/, i);
                pp_st_f32(model + 512 /*Model952.main*/ + 16 /*Record24.scale*/, pp_ld_f32(0x801543CCu));
                pp_st_u8(0x8011AD8Cu + 3 /*Color4.a*/, 192);
                if (pp_ld_u32(0x801174B4u) & 256)
                    flags = 1;
                else
                    flags = 15;
                created = pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(0x8011AD90u), pp_ai(pp_ld_u16(0x80161368u + 12 /*Resource16.single*/)), pp_ai(0x8011AD8Cu), pp_ai((u16)(flags | 33280)), pp_ai(1));
                pp_st_s16(model + 512 /*Model952.main*/ + 6 /*Record24.handle*/, (s16)((s32)(created - 0x8015B268u) / 88));
                if (pp_ld_s16(0x8014A108u) < 2 || pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*Config8.mode*/) != 6)
                    continue;
                owner = i;
                pp_copy(_fp + 0, 0x8011B574u, 4u);
                peer = model + 536 /*Model952.peers*/;
                if (pp_ld_s32(0x8014A110u) == 6)
                    {
                        pp_st_u8(_fp + 0 + 0 /*Color4.r*/, pp_ld_u8(0x8011B558u + (u32)pp_ld_s8(0x8012E67Cu + (u32)i * 1u) * 4u + 0 /*Color4.r*/));
                        pp_st_u8(_fp + 0 + 1 /*Color4.g*/, pp_ld_u8(0x8011B558u + (u32)pp_ld_s8(0x8012E67Cu + (u32)i * 1u) * 4u + 1 /*Color4.g*/));
                        pp_st_u8(_fp + 0 + 2 /*Color4.b*/, pp_ld_u8(0x8011B558u + (u32)pp_ld_s8(0x8012E67Cu + (u32)i * 1u) * 4u + 2 /*Color4.b*/));
                        pp_st_u8(_fp + 0 + 3 /*Color4.a*/, pp_ld_u8(0x8011B558u + (u32)pp_ld_s8(0x8012E67Cu + (u32)i * 1u) * 4u + 3 /*Color4.a*/));
                    }
                else
                    {
                        pp_st_u8(_fp + 0 + 0 /*Color4.r*/, pp_ld_u8(0x8011B558u + (u32)i * 4u + 0 /*Color4.r*/));
                        pp_st_u8(_fp + 0 + 1 /*Color4.g*/, pp_ld_u8(0x8011B558u + (u32)i * 4u + 1 /*Color4.g*/));
                        pp_st_u8(_fp + 0 + 2 /*Color4.b*/, pp_ld_u8(0x8011B558u + (u32)i * 4u + 2 /*Color4.b*/));
                        pp_st_u8(_fp + 0 + 3 /*Color4.a*/, pp_ld_u8(0x8011B558u + (u32)i * 4u + 3 /*Color4.a*/));
                    }
                for (j = 0; j < pp_ld_s16(0x80151AD0u); j++)
                    {
                        if (i == j)
                            continue;
                        pp_st_u32(peer + 20 /*Record24.callback*/, 0x8008C884u);
                        pp_st_s16(peer + 8 /*Record24.owner*/, i);
                        pp_st_s16(peer + 4 /*Record24.target*/, (s16)j);
                        if (pp_ld_s32(0x8014A110u) == 6)
                            created = pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(0x8011AD90u), pp_ai(pp_ld_u16(0x80161368u + 14 /*Resource16.peer*/)), pp_ai(_fp + 0), pp_ai((u16)((1 << j) | 12800)), pp_ai(1));
                        else
                            created = pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(0x8011AD90u), pp_ai(pp_ld_u16(0x80161368u + 14 /*Resource16.peer*/)), pp_ai(_fp + 0), pp_ai((u16)((1 << j) | 4608)), pp_ai(1));
                        pp_st_u16(created + 6 /*Record88.state*/, 1);
                        pp_st_s16(peer + 6 /*Record24.handle*/, (s16)((s32)(created - 0x8015B268u) / 88));
                        ({ u32 _o = peer; peer += 24u; _o; });
                    }
                while (peer < 0x80152818u + (u32)owner * 952u + 536 /*Model952.peers*/ + 2 * 24u)
                    {
                        pp_st_u32(peer + 20 /*Record24.callback*/, 0);
                        pp_st_s16(peer + 6 /*Record24.handle*/, -1);
                        ({ u32 _o = peer; peer += 24u; _o; });
                    }
            }
    }
}

PPRet pp_thunk_car_models_quads_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_models_quads_create();
    return r;
}
const PPPortInfo pp_info_car_models_quads_create = { "car_models_quads_create", 0x800B1B48u, "", 'v', 32, pp_thunk_car_models_quads_create, 'g' };
