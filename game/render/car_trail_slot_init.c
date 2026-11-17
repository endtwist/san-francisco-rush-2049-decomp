/*
 * car_trail_slot_init — sets up one trail visual slot (index idx) of a car.
 *
 * The slot lives in the car record at +656 + 24 * idx. In game modes 2 and 6,
 * or when the car's +0x7CA word is nonzero, it only clears the callback.
 * Otherwise it sets the callback (0x800924F4), slot and index, creates a
 * scene object with a texture id from the table at 0x801427C0 (base 224),
 * poses it at a height read from 0x8011B4B8 per car type, hides it and calls
 * car_vis_flag_clear for the slot.
 *
 * ROM: 0x800B0A88 (448 bytes)
 */
#include "pp_rt.h"

void pp_car_trail_slot_init(s16 slot, s16 idx);

/* car_trail_slot_init @ 0x800B0A88 */
void pp_car_trail_slot_init(s16 slot, s16 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 h;
        s32 k;
        s32 b8;
        if (pp_ld_s32(0x8014A110u) == 2 || pp_ld_s32(0x8014A110u) == 6 || (h = 0x8014A250u + (u32)slot * 2056u, pp_ld_s16(h + 1994 /*HudRec.s7CA*/) != 0))
            {
                pp_st_u32(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 20 /*SndSlot.cb*/, 0);
                return;
            }
        pp_st_u32(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 20 /*SndSlot.cb*/, 0x800924F4u);
        pp_st_s16(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 8 /*SndSlot.slot*/, slot);
        pp_st_s32(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 12 /*SndSlot.idx*/, idx);
        b8 = pp_ld_u8(h + 8 /*HudRec.b8*/);
        pp_st_f32(_fp + 0 + 0 * 4u, 0.0f);
        pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(0x8011B4B8u + (u32)(b8 * 12) * 1u));
        k = pp_ld_s8(0x80111299u + (u32)(slot * 13 + b8) * 1u) * 4 + idx + 224;
        pp_st_s16(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/, (s16)(s32)pp_call_i(0x800AF5E0u, "iiiiiii", "scene_node_create_owned", 7, pp_ai((u32)(s32)pp_ld_u16(0x801427C0u + (u32)k * 2u)), pp_ai(15), pp_ai((u32)pp_ld_s32(0x80139320u + (u32)slot * 64u + 0 /*SndCtl.first*/)), pp_ai(0), pp_ai((u32)(s32)slot), pp_ai((u32)-1), pp_ai(1)));
        pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)pp_ld_s16(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/)), pp_ai(_fp + 0), pp_ai(0));
        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/)), pp_ai(1), pp_ai(15));
        pp_call_v(0x80092484u, "ii", "car_vis_flag_clear", 2, pp_ai((u32)slot), pp_ai((u32)idx));
    }
}

PPRet pp_thunk_car_trail_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_trail_slot_init((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_trail_slot_init = { "car_trail_slot_init", 0x800B0A88u, "ii", 'v', 32, pp_thunk_car_trail_slot_init, 'g' };
