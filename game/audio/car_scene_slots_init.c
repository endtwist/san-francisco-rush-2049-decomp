/*
 * car_scene_slots_init — sets up a car's sound and animation slots.
 *
 * Calls car_slot_nodes_init(slot) and car_part_slots_init(slot). When debug_flags &
 * 8 is clear, or the Expansion Pak flag at 0x80156994 is non-zero, the two
 * trail slots (car_trail_slot_init, idx 0 and 1) and the two animation slots
 * (car_anim_slot_init, idx 0 and 1) are set up; game_mode 6 also calls
 * func_8038c910. If byte 0x8014978C is 3 or 5, two 8 x u16 tables (0x8011B58C,
 * 0x8011B5AC) are copied to +320 and +336 of the block at *(0x8013FEF4 + slot *
 * 24). Finally the car's callback slots (car + 272, 24 bytes each) are filled:
 * slot 0 gets the callback 0x8008BEA4, slots 6..9 get 0x8008D93C with index i,
 * time 0x801543CC and handle from the slot's table at 0x80139320 + slot * 64 +
 * 28.
 *
 * The two slot initialisers leave the callback at 0 in game_mode 2 and 6 and
 * for a player whose HUD record (0x8014A250 + slot * 2056) has a non-zero s16
 * at +1994. Otherwise each stores its callback (trail 0x800924F4, animation
 * 0x80091874), creates a scene node from the texture table at 0x801427C0 and
 * hides it; the trail slot also positions the node at a height from 0x8011B4B8
 * and calls car_vis_flag_clear.
 *
 * ROM: 0x800B0C48 (600 bytes)
 * ROM: 0x800B08FC (396 bytes)  car_anim_slot_init
 * ROM: 0x800B0A88 (448 bytes)  car_trail_slot_init
 */
#include "pp_rt.h"

static void pp_car_anim_slot_init(s16 slot, s16 idx);
static void pp_car_trail_slot_init(s16 slot, s16 idx);
void pp_car_scene_slots_init(s16 slot);

static void pp_car_anim_slot_init(s16 slot, s16 idx)
{
    {
        u32 h;
        s32 k;
        s32 hd;
        if (pp_ld_s32(0x8014A110u) == 2 || pp_ld_s32(0x8014A110u) == 6 || (h = 0x8014A250u + (u32)slot * 2056u, pp_ld_s16(h + 1994 /*HudRec.s7CA*/) != 0))
            {
                pp_st_u32(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 20 /*SndSlot.cb*/, 0);
                return;
            }
        pp_st_u32(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 20 /*SndSlot.cb*/, 0x80091874u);
        pp_st_s16(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 8 /*SndSlot.slot*/, slot);
        pp_st_s32(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 12 /*SndSlot.idx*/, idx);
        k = pp_ld_s8(0x80111299u + (u32)(slot * 13 + pp_ld_u8(h + 8 /*HudRec.b8*/)) * 1u) * 4 + idx + 226;
        pp_st_s16(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/, (s16)(s32)pp_call_i(0x800AF5E0u, "iiiiiii", "scene_node_create_owned", 7, pp_ai((u32)(s32)pp_ld_u16(0x801427C0u + (u32)k * 2u)), pp_ai(15), pp_ai((u32)(s32)pp_ld_s16(0x80152818u + (u32)slot * 952u + 656 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/)), pp_ai(0), pp_ai((u32)(s32)slot), pp_ai((u32)-1), pp_ai(1)));
        hd = pp_ld_s16(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/);
        pp_st_f32((u32)(pp_ld_s32(0x8012E708u + (u32)(hd * 68) * 1u) + 40), pp_ld_f32(0x80123C1Cu));
        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/)), pp_ai(1), pp_ai(15));
    }
}

static void pp_car_trail_slot_init(s16 slot, s16 idx)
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

void pp_car_scene_slots_init(s16 slot)
{
    {
        u32 dst;
        u32 car;
        s16 i;
        s32 t;
        pp_call_v(0x800AF690u, "i", "car_slot_nodes_init", 1, pp_ai((u32)slot));
        pp_call_v(0x800AC8D4u, "i", "car_part_slots_init", 1, pp_ai((u32)slot));
        t = pp_ld_s32(0x801174B4u) & 8;
        if (t == 0 || (t != 0 && pp_ld_s8(0x80156994u) != 0))
            {
                pp_car_trail_slot_init(slot, 0);
                pp_car_trail_slot_init(slot, 1);
                pp_car_anim_slot_init(slot, 0);
                pp_car_anim_slot_init(slot, 1);
            }
        if (pp_ld_s32(0x8014A110u) == 6)
            {
                (s32)pp_call_i(0x8038C910u, "i", "func_8038c910", 1, pp_ai((u32)slot));
            }
        dst = pp_ld_u32(0x8013FEF4u + (u32)slot * 24 * 1u);
        if (pp_ld_s8(0x8014978Cu) == 3 || pp_ld_s8(0x8014978Cu) == 5)
            {
                pp_st_u16(dst + 320 * 1u + 0 * 2u, pp_ld_u16(0x8011B58Cu + 0 * 2u));
                pp_st_u16(dst + 320 * 1u + 1 * 2u, pp_ld_u16(0x8011B58Cu + 1 * 2u));
                pp_st_u16(dst + 320 * 1u + 2 * 2u, pp_ld_u16(0x8011B58Cu + 2 * 2u));
                pp_st_u16(dst + 320 * 1u + 3 * 2u, pp_ld_u16(0x8011B58Cu + 3 * 2u));
                pp_st_u16(dst + 320 * 1u + 4 * 2u, pp_ld_u16(0x8011B58Cu + 4 * 2u));
                pp_st_u16(dst + 320 * 1u + 5 * 2u, pp_ld_u16(0x8011B58Cu + 5 * 2u));
                pp_st_u16(dst + 320 * 1u + 6 * 2u, pp_ld_u16(0x8011B58Cu + 6 * 2u));
                pp_st_u16(dst + 320 * 1u + 7 * 2u, pp_ld_u16(0x8011B58Cu + 7 * 2u));
                pp_st_u16(dst + 336 * 1u + 0 * 2u, pp_ld_u16(0x8011B5ACu + 0 * 2u));
                pp_st_u16(dst + 336 * 1u + 1 * 2u, pp_ld_u16(0x8011B5ACu + 1 * 2u));
                pp_st_u16(dst + 336 * 1u + 2 * 2u, pp_ld_u16(0x8011B5ACu + 2 * 2u));
                pp_st_u16(dst + 336 * 1u + 3 * 2u, pp_ld_u16(0x8011B5ACu + 3 * 2u));
                pp_st_u16(dst + 336 * 1u + 4 * 2u, pp_ld_u16(0x8011B5ACu + 4 * 2u));
                pp_st_u16(dst + 336 * 1u + 5 * 2u, pp_ld_u16(0x8011B5ACu + 5 * 2u));
                pp_st_u16(dst + 336 * 1u + 6 * 2u, pp_ld_u16(0x8011B5ACu + 6 * 2u));
                pp_st_u16(dst + 336 * 1u + 7 * 2u, pp_ld_u16(0x8011B5ACu + 7 * 2u));
            }
        car = 0x80152818u + (u32)slot * 952u;
        pp_st_u32(car + 272 /*CarS.snd*/ + 0 * 24u + 20 /*SndSlot.cb*/, 0x8008BEA4u);
        pp_st_s16(car + 272 /*CarS.snd*/ + 0 * 24u + 8 /*SndSlot.slot*/, slot);
        i = 0;
        do
            {
                pp_st_s16(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 4 /*SndSlot.f4*/, i);
                pp_st_u32(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 20 /*SndSlot.cb*/, 0x8008D93Cu);
                pp_st_s16(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 8 /*SndSlot.slot*/, slot);
                pp_st_s32(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 12 /*SndSlot.idx*/, 0);
                pp_st_f32(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 16 /*SndSlot.t*/, pp_ld_f32(0x801543CCu));
                pp_st_s16(car + 272 /*CarS.snd*/ + (u32)(6 + i) * 24u + 6 /*SndSlot.handle*/, (s16)pp_ld_s32(0x80139320u + (u32)slot * 64u + 28 /*SndCtl.vals*/ + (u32)i * 4u));
                i++;
            }
        while (i < 4);
    }
}

PPRet pp_thunk_car_scene_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_scene_slots_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_scene_slots_init = { "car_scene_slots_init", 0x800B0C48u, "i", 'v', 32, pp_thunk_car_scene_slots_init, 'g' };
