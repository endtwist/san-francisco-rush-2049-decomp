/*
 * car_anim_slot_init — sets up one extra visual slot (index idx) of a car.
 *
 * The slot lives in the car record at +704 + 24 * idx. In game modes 2 and 6,
 * or when the car's +0x7CA word is nonzero, it only clears the slot callback.
 * Otherwise it sets the callback (0x80091874), slot and index, creates a scene
 * object whose texture id comes from the table at 0x801427C0 (entry chosen
 * from the car type plus idx, base 226), moves the node by a constant
 * (0x80123C1C) and hides it.
 *
 * ROM: 0x800B08FC (396 bytes)  car_anim_slot_init
 * ROM: 0x8008B3A0 (40 bytes)  scene_node_matrix_get
 */
#include "pp_rt.h"

void pp_car_anim_slot_init(s16 slot, s16 idx);
static s32 pp_scene_node_matrix_get(s16 arg0);

/* car_anim_slot_init @ 0x800B08FC */
void pp_car_anim_slot_init(s16 slot, s16 idx)
{
    {
        u32 h;
        s32 k;
        s16 hd;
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
        pp_st_f32((u32)(pp_scene_node_matrix_get(hd) + 40), pp_ld_f32(0x80123C1Cu));
        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(0x80152818u + (u32)slot * 952u + 704 * 1u + (u32)idx * 24u + 6 /*SndSlot.handle*/)), pp_ai(1), pp_ai(15));
    }
}

PPRet pp_thunk_car_anim_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_anim_slot_init((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_anim_slot_init = { "car_anim_slot_init", 0x800B08FCu, "ii", 'v', 32, pp_thunk_car_anim_slot_init, 'g' };

static /* scene_node_matrix_get @ 0x8008B3A0 */
s32 pp_scene_node_matrix_get(s16 arg0)
{
    {
        return pp_ld_s32(0x8012E708u + (u32)(arg0 * 68) * 1u);
    }
}
