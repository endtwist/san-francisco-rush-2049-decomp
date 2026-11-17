/*
 * car_slot_nodes_init — sets up the scene nodes of one car slot.
 *
 * Takes a car slot index and works on the slot record at 0x80139320 + slot * 64
 * and the car record at 0x80152818 + slot * 952. It stores a callback address
 * (0x80093B20) at car +628, copies the slot's root node id to car +614 and the
 * slot index to car +616, and shows that node (scene_node_show). When the slot's
 * flag byte at 0x8014A258 + slot * 2056 is 2 it also creates three model nodes
 * with scene_node_create_owned from the ids at 0x8014296C, 0x8014296E and 0x8014296A,
 * keeps their handles in the slot record (+8, +12, +4) and sets the car's scale
 * values at +888, +892 and +884 to 0.25, 0.5 and 0.25. In game mode 4 or 6 with
 * the s16 at 0x8014A108 at 3 or more, the node in slot +20 is hidden.
 *
 * ROM: 0x800AF690 (436 bytes)
 */
#include "pp_rt.h"

void pp_car_slot_nodes_init(s16 arg0);

void pp_car_slot_nodes_init(s16 arg0)
{
    {
        u32 temp_s1;
        u32 temp_s2;
        temp_s2 = (u32)(arg0 << 6) * 1u + 0x80139320u;
        temp_s1 = 0x80152818u + (u32)arg0 * 952u;
        pp_st_s32(temp_s1 + 628 * 1u, (s32)0x80093B20u);
        pp_st_s16(temp_s1 + 614 * 1u, (s16)pp_ld_s32(temp_s2 + 0 * 1u));
        pp_st_s16(temp_s1 + 616 * 1u, arg0);
        (s32)pp_call_i(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)(s32)pp_ld_s16(temp_s1 + 614 * 1u)), pp_ai(0), pp_ai(15));
        if (pp_ld_u8(0x8014A258u + (u32)(arg0 * 2056) * 1u) == 2)
            {
                pp_st_s32(temp_s2 + 8 * 1u, (s32)pp_call_i(0x800AF5E0u, "iiiiiii", "scene_node_create_owned", 7, pp_ai((u32)(s32)pp_ld_u16(0x8014296Cu)), pp_ai(15), pp_ai((u32)-1), pp_ai(270336), pp_ai((u32)(s32)arg0), pp_ai((u32)-1), pp_ai(1)));
                pp_st_f32(temp_s1 + 888 * 1u, 0.25f);
                pp_st_s32(temp_s2 + 12 * 1u, (s32)pp_call_i(0x800AF5E0u, "iiiiiii", "scene_node_create_owned", 7, pp_ai((u32)(s32)pp_ld_u16(0x8014296Eu)), pp_ai(15), pp_ai((u32)-1), pp_ai(270336), pp_ai((u32)(s32)arg0), pp_ai((u32)-1), pp_ai(1)));
                pp_st_f32(temp_s1 + 892 * 1u, 0.5f);
                pp_st_s32(temp_s2 + 4 * 1u, (s32)pp_call_i(0x800AF5E0u, "iiiiiii", "scene_node_create_owned", 7, pp_ai((u32)(s32)pp_ld_u16(0x8014296Au)), pp_ai(15), pp_ai((u32)-1), pp_ai(270336), pp_ai((u32)(s32)arg0), pp_ai((u32)-1), pp_ai(1)));
                pp_st_f32(temp_s1 + 884 * 1u, 0.25f);
            }
        if ((pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4) && pp_ld_s16(0x8014A108u) >= 3)
            {
                (s32)pp_call_i(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(temp_s2 + 20 * 1u)), pp_ai(1), pp_ai(15));
            }
    }
}

PPRet pp_thunk_car_slot_nodes_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slot_nodes_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slot_nodes_init = { "car_slot_nodes_init", 0x800AF690u, "i", 'v', 32, pp_thunk_car_slot_nodes_init, 'g' };
