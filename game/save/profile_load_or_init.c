/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : profile_load_or_init
 *   ROM addr : 0x800CD058   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/group.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_load_or_init.c (see docs/058). */
#include "pp_rt.h"

static void pp_profile_records_rebuild(u32 p, s32 idx);
static void pp_profile_init(u32 h);
static s32 pp_profile_load(u32 h);
void pp_profile_load_or_init(u32 h);

static /* draw_number @ 0x800C760C: mechanically ported by port.py */
void pp_profile_records_rebuild(u32 p, s32 idx)
{
    {
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(0), pp_ai((u32)pp_ld_s8(0x8011103Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(1), pp_ai((u32)pp_ld_s8(0x80111080u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(2), pp_ai((u32)pp_ld_s8(0x8011119Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(3), pp_ai((u32)pp_ld_s8(0x80111230u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(4), pp_ai((u32)pp_ld_s8(0x8011128Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(5), pp_ai((u32)pp_ld_s8(0x80111604u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(6), pp_ai((u32)pp_ld_s8(0x80111648u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(7), pp_ai((u32)pp_ld_s8(0x8011168Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(8), pp_ai((u32)pp_ld_s8(0x8011157Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(9), pp_ai((u32)pp_ld_s8(0x801115C0u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(10), pp_ai((u32)pp_f2i_s8(pp_ld_f32(0x801112DCu + (u32)idx * 4u) * 1.0e2f - 75.0f)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(11), pp_ai((u32)pp_f2i_s8(pp_ld_f32(0x801113E0u + (u32)idx * 4u) * 1.0e2f - 75.0f)));
    }
}

static /* profile_init @ 0x800CCCCC: mechanically ported by port.py */
void pp_profile_init(u32 h)
{
    {
        u32 data;
        s32 i;
        s8 saved;
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(h)), pp_ai(0), pp_ai(44));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(h) + 44 * 1u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(data), pp_ai(0), pp_ai(2064));
        pp_st_u8(data + 12 * 1u, 16);
        pp_call_v(0x800C77C4u, "i", "profile_controls_default", 1, pp_ai(data + 60 * 1u));
        pp_st_u8(data + 70 * 1u, 1);
        pp_st_s32(data + 56 * 1u, (s32)pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(data + 60 * 1u), pp_ai(11)));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(h) + 33 * 1u), pp_ai(data + 60 * 1u), pp_ai(11));
        for (i = 0; i < 13; i++)
            {
                pp_profile_records_rebuild(h, i);
            }
        for (i = 0; i < 21; i++)
            {
                pp_call_v(0x800B4818u, "iii", "profile_option_set", 3, pp_ai(h), pp_ai((u8)i), pp_ai((u32)(s8)pp_call_i(0x800CCB40u, "i", "option_default_get", 1, pp_ai((u32)i))));
            }
        saved = pp_ld_s8(0x8014978Cu);
        for (pp_st_s8(0x8014978Cu, 0); pp_ld_s8(0x8014978Cu) < 19; pp_st_s8(0x8014978Cu, (s8)(pp_ld_s8(0x8014978Cu) + 1)))
            {
                for (i = 21; i < 41; i++)
                    {
                        pp_call_v(0x800B4818u, "iii", "profile_option_set", 3, pp_ai(h), pp_ai((u8)i), pp_ai((u32)(s8)pp_call_i(0x800CCB40u, "i", "option_default_get", 1, pp_ai((u32)i))));
                    }
            }
        pp_st_s8(0x8014978Cu, saved);
        for (pp_st_u8(data + 71 * 1u, 0); pp_ld_u8(data + 71 * 1u) < 7; pp_st_u8(data + 71 * 1u, (u8)(pp_ld_u8(data + 71 * 1u) + 1)))
            {
                pp_call_v(0x800CCA04u, "ii", "profile_car_set", 2, pp_ai(h), pp_ai(2));
                pp_call_v(0x800CC8C8u, "ii", "profile_view_set", 2, pp_ai(h), pp_ai(2));
            }
        pp_st_u8(data + 71 * 1u, 0);
    }
}

static /* profile_load @ 0x800CCEFC: mechanically ported by port.py */
s32 pp_profile_load(u32 h)
{
    {
        u32 obj;
        u32 data;
        s32 i;
        obj = pp_ld_u32(h);
        if (pp_ld_u32(obj + 44 * 1u) != 0)
            {
                return 1;
            }
        pp_call_v(0x800A2990u, "iii", "pak_note_load", 3, pp_ai(pp_ld_u32(obj + 8 * 1u)), pp_ai(0), pp_ai((u32)pp_ld_s32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 64 * 1u)));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 72 * 1u);
        if (data == 0)
            {
                return 0;
            }
        pp_st_u32(obj + 44 * 1u, data);
        if ((s32)pp_call_i(0x800C7818u, "ii", "pak_note_check_repair", 2, pp_ai(h), pp_ai(0)) && !(s32)pp_call_i(0x800C7818u, "ii", "pak_note_check_repair", 2, pp_ai(h), pp_ai(1)))
            {
                return 0;
            }
        pp_call_v(0x800CCE5Cu, "ii", "profile_ctrl_config_set", 2, pp_ai(h), pp_ai(obj + 33 * 1u));
        if ((s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(obj + 20 * 1u), pp_ai(0x801211CCu)) == 0)
            {
                pp_st_s8(0x801164A1u, 1);
                for (i = 1; i < 21; i++)
                    {
                    }
                pp_st_s16(0x801164A4u + 14 * 2u, 1);
                pp_st_s16(0x801164A4u + 15 * 2u, 1);
                pp_st_s16(0x801164A4u + 16 * 2u, 1);
                pp_st_s8(0x801148E4u, 1);
            }
        return 1;
    }
}

/* profile_load_or_init @ 0x800CD058: mechanically ported by port.py */
void pp_profile_load_or_init(u32 h)
{
    {
        if (pp_ld_s32(pp_ld_u32(h) + 8 * 1u) != 0)
            {
                if (pp_profile_load(h))
                    {
                        pp_call_v(0x800A2680u, "i", "pak_note_delete", 1, pp_ai(pp_ld_u32(pp_ld_u32(h) + 8 * 1u)));
                    }
            }
        else
            {
                pp_profile_init(h);
            }
    }
}

PPRet pp_thunk_profile_load_or_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_load_or_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_load_or_init = { "profile_load_or_init", 0x800CD058u, "i", 'v', 32, pp_thunk_profile_load_or_init, 'g' };
