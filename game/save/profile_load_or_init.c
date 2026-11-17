/*
 * profile_load_or_init — loads a profile from its pak note or makes a new one.
 *
 * Takes a profile handle. When the handle's object has a pak note (+8) the
 * profile is loaded from it, and on success the note is released with
 * pak_note_delete. When there is no note a fresh profile is built with
 * profile_init.
 * Includes private copies of profile_load (ROM 0x800CCEFC), profile_init (ROM
 * 0x800CCCCC) and profile_car_parts_default_set (ROM 0x800C760C).
 *
 * ROM: 0x800CD058 (156 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_profile_car_parts_default_set(u32 p, s32 idx);
static void pp_profile_init(u32 h);
static s32 pp_profile_load(u32 h);
void pp_profile_load_or_init(u32 h);

static
void pp_profile_car_parts_default_set(u32 p, s32 idx)
{
    {
        profile_car_part_set(p, (u8)idx, 0, pp_ld_s8(0x8011103Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 1, pp_ld_s8(0x80111080u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 2, pp_ld_s8(0x8011119Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 3, pp_ld_s8(0x80111230u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 4, pp_ld_s8(0x8011128Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 5, pp_ld_s8(0x80111604u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 6, pp_ld_s8(0x80111648u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 7, pp_ld_s8(0x8011168Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 8, pp_ld_s8(0x8011157Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 9, pp_ld_s8(0x801115C0u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 10, pp_f2i_s8(pp_ld_f32(0x801112DCu + (u32)idx * 4u) * 1.0e2f - 75.0f));
        profile_car_part_set(p, (u8)idx, 11, pp_f2i_s8(pp_ld_f32(0x801113E0u + (u32)idx * 4u) * 1.0e2f - 75.0f));
    }
}

static
void pp_profile_init(u32 h)
{
    {
        u32 data;
        s32 i;
        s8 saved;
        rom_memset(pp_ld_u32(h), 0, 44);
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(h) + 44 * 1u));
        rom_memset(data, 0, 2064);
        pp_st_u8(data + 12 * 1u, 16);
        profile_controls_default(data + 60 * 1u);
        pp_st_u8(data + 70 * 1u, 1);
        pp_st_s32(data + 56 * 1u, pak_block_checksum(data + 60 * 1u, 11));
        rom_memcpy(pp_ld_u32(h) + 33 * 1u, data + 60 * 1u, 11);
        for (i = 0; i < 13; i++)
            {
                pp_profile_car_parts_default_set(h, i);
            }
        for (i = 0; i < 21; i++)
            {
                profile_option_set(h, (u8)i, (s8)option_default_get(i));
            }
        saved = pp_ld_s8(0x8014978Cu);
        for (pp_st_s8(0x8014978Cu, 0); pp_ld_s8(0x8014978Cu) < 19; pp_st_s8(0x8014978Cu, (s8)(pp_ld_s8(0x8014978Cu) + 1)))
            {
                for (i = 21; i < 41; i++)
                    {
                        profile_option_set(h, (u8)i, (s8)option_default_get(i));
                    }
            }
        pp_st_s8(0x8014978Cu, saved);
        for (pp_st_u8(data + 71 * 1u, 0); pp_ld_u8(data + 71 * 1u) < 7; pp_st_u8(data + 71 * 1u, (u8)(pp_ld_u8(data + 71 * 1u) + 1)))
            {
                profile_car_set(h, 2);
                profile_view_set(h, 2);
            }
        pp_st_u8(data + 71 * 1u, 0);
    }
}

static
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
        pak_note_load(pp_ld_u32(obj + 8 * 1u), 0, pp_ld_s32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 64 * 1u));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 72 * 1u);
        if (data == 0)
            {
                return 0;
            }
        pp_st_u32(obj + 44 * 1u, data);
        if (pak_note_check_repair(h, 0) && !pak_note_check_repair(h, 1))
            {
                return 0;
            }
        profile_ctrl_config_set(h, obj + 33 * 1u);
        if (rom_strcmp(obj + 20 * 1u, 0x801211CCu) == 0)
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

void pp_profile_load_or_init(u32 h)
{
    {
        if (pp_ld_s32(pp_ld_u32(h) + 8 * 1u) != 0)
            {
                if (pp_profile_load(h))
                    {
                        pak_note_delete(pp_ld_u32(pp_ld_u32(h) + 8 * 1u));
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
