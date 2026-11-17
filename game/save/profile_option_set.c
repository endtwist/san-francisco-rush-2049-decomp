/*
 * profile_option_set — writes one option value into a profile.
 *
 * Arguments are a profile handle, an option selector and a signed value. Nothing
 * happens when the handle has no profile data or the value is already stored.
 * Selectors below 21 are general options, stored at +32 + selector with the
 * checksum word at +28 recomputed over the 21 bytes (25 bytes marked dirty).
 * Selectors 21 and up are per-track options placed by the track index at
 * 0x8014978C like profile_option_get does: indexes 0-5 and 19-24 write the table
 * at +80 (checksum at +72 over 16 bytes), 6-13 the table at +100 (checksum at +92
 * over 12), 14-17 the table at +116 (checksum at +108 over 16) and anything else
 * the table at +136 (checksum at +128 over 8). Each write marks the block dirty in
 * the pak note. An unknown selector writes nothing.
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 * The table at +80 is written by a helper named profile_track_option_set in the code.
 *
 * ROM: 0x800B4818 (720 bytes)
 * ROM: 0x800B4738  profile_track_option_set
 */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
static void pp_profile_track_option_set(u32 handle, u8 selector, s8 value);
static void pp_profile_option_primary_set(u32 handle, u8 selector, s8 value);
static void pp_profile_option_secondary_set(u32 handle, u8 selector, s8 value);
static void pp_profile_option_fallback_set(u32 handle, u8 selector, s8 value);
void pp_profile_option_set(u32 handle, u8 selector, s8 value);

static
u32 pp_pak_block_checksum(u32 data, u32 size)
{
    {
        u32 cursor = data;
        u32 result = 0;
        u32 value;
        while (size != 0)
            {
                value = pp_ld_u8(cursor);
                switch (value & 7)
                    {
                        case ((u32)0):
                            result = result - value;
                        cursor++;
                        break;
                        case ((u32)1):
                            result = result | value;
                        cursor++;
                        break;
                        case ((u32)2):
                            result = result & value;
                        cursor++;
                        break;
                        case ((u32)3):
                            result = result ^ value;
                        cursor++;
                        break;
                        case ((u32)4):
                            result = result * value;
                        cursor++;
                        break;
                        case ((u32)5):
                            result = pp_div_u32(result, value);
                        cursor++;
                        break;
                        default:
                            result = result + value;
                        cursor++;
                        break;
                    }
                size--;
            }
        return result;
    }
}

static
void pp_profile_track_option_set(u32 handle, u8 selector, s8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 field;
        switch ((s32)selector)
            {
                case 21:
                    field = data + 80 * 1u;
                break;
                case 22:
                    field = data + 81 * 1u;
                break;
                case 23:
                    field = data + 82 * 1u;
                break;
                case 24:
                    field = data + 83 * 1u;
                break;
                case 26:
                    field = data + 84 * 1u;
                break;
                case 27:
                    field = data + 85 * 1u;
                break;
                case 28:
                    field = data + 86 * 1u;
                break;
                case 29:
                    field = data + 87 * 1u;
                break;
                case 30:
                    field = data + 88 * 1u;
                break;
                case 31:
                    field = data + 89 * 1u;
                break;
                default:
                    return;
            }
        if (value == pp_ld_s8(field))
            return;
        pp_st_s8(field, value);
        pp_st_u32(data + 72 * 1u, pp_pak_block_checksum(data + 76 * 1u, 16));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 72 * 1u), pp_ai(20));
    }
}

static
void pp_profile_option_primary_set(u32 handle, u8 selector, s8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 field;
        switch ((s32)selector)
            {
                case 23:
                    field = data + 100 * 1u;
                break;
                case 28:
                    field = data + 101 * 1u;
                break;
                case 29:
                    field = data + 102 * 1u;
                break;
                case 30:
                    field = data + 103 * 1u;
                break;
                case 37:
                    field = data + 104 * 1u;
                break;
                case 38:
                    field = data + 105 * 1u;
                break;
                case 39:
                    field = data + 106 * 1u;
                break;
                case 40:
                    field = data + 107 * 1u;
                break;
                default:
                    return;
            }
        if (value == pp_ld_s8(field))
            return;
        pp_st_s8(field, value);
        pp_st_u32(data + 92 * 1u, pp_pak_block_checksum(data + 96 * 1u, 12));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 92 * 1u), pp_ai(16));
    }
}

static
void pp_profile_option_secondary_set(u32 handle, u8 selector, s8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 field;
        switch ((s32)selector)
            {
                case 23:
                    field = data + 116 * 1u;
                break;
                case 28:
                    field = data + 117 * 1u;
                break;
                case 29:
                    field = data + 118 * 1u;
                break;
                case 30:
                    field = data + 119 * 1u;
                break;
                case 32:
                    field = data + 120 * 1u;
                break;
                case 33:
                    field = data + 121 * 1u;
                break;
                case 34:
                    field = data + 122 * 1u;
                break;
                case 35:
                    field = data + 123 * 1u;
                break;
                case 36:
                    field = data + 124 * 1u;
                break;
                default:
                    return;
            }
        if (value == pp_ld_s8(field))
            return;
        pp_st_s8(field, value);
        pp_st_u32(data + 108 * 1u, pp_pak_block_checksum(data + 112 * 1u, 16));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 108 * 1u), pp_ai(20));
    }
}

static
void pp_profile_option_fallback_set(u32 handle, u8 selector, s8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 field;
        switch ((s32)selector)
            {
                case 23:
                    field = data + 136 * 1u;
                break;
                case 28:
                    field = data + 137 * 1u;
                break;
                case 29:
                    field = data + 138 * 1u;
                break;
                case 30:
                    field = data + 139 * 1u;
                break;
                default:
                    return;
            }
        if (value == pp_ld_s8(field))
            return;
        pp_st_s8(field, value);
        pp_st_u32(data + 128 * 1u, pp_pak_block_checksum(data + 132 * 1u, 8));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 128 * 1u), pp_ai(12));
    }
}

void pp_profile_option_set(u32 handle, u8 selector, s8 value)
{
    {
        u32 data;
        u32 field;
        s32 mode;
        if (pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) == 0)
            return;
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        if (selector < 21)
            {
                field = data + 32 * 1u + (u32)(s32)selector * 1u;
                if (value == pp_ld_s8(field))
                    return;
                pp_st_s8(field, value);
                pp_st_u32(data + 28 * 1u, pp_pak_block_checksum(data + 32 * 1u, 21));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 28 * 1u), pp_ai(25));
                return;
            }
        mode = pp_ld_s8(0x8014978Cu);
        if (mode >= 0 && mode < 6)
            {
                pp_profile_track_option_set(handle, selector, value);
                return;
            }
        else
            if (mode >= 19 && mode < 25)
                {
                    pp_profile_track_option_set(handle, selector, value);
                    return;
                }
            else
                if (mode >= 6 && mode < 14)
                    {
                        pp_profile_option_primary_set(handle, selector, value);
                        return;
                    }
                else
                    if (mode >= 14 && mode < 18)
                        {
                            pp_profile_option_secondary_set(handle, selector, value);
                            return;
                        }
                    else
                        {
                            pp_profile_option_fallback_set(handle, selector, value);
                            return;
                        }
    }
}

PPRet pp_thunk_profile_option_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_option_set(a[0].v.i, (u8)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_option_set = { "profile_option_set", 0x800B4818u, "iii", 'v', 32, pp_thunk_profile_option_set, 'g' };
