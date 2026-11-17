/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_option_toggle
 *   ROM addr : 0x800CDCAC   size: 316 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_a86/group.c (byte-matched; lock src/blob/groups/codex_menu_a86/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_colour_set.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_profile_colour_set(u32 handle, u8 value);

static /* format_string_parse @ 0x800B466C: mechanically ported by port.py */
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

/* menu_option_toggle @ 0x800CDCAC: mechanically ported by port.py */
void pp_profile_colour_set(u32 handle, u8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        switch ((s32)pp_ld_u8(data + 71 * 1u))
            {
                case 0:
                    case 1:
                        case 2:
                            case 3:
                                if (value == pp_ld_u8(data + 78 * 1u))
                                    return;
                pp_st_u8(data + 78 * 1u, value);
                pp_st_u32(data + 72 * 1u, pp_pak_block_checksum(data + 76 * 1u, 16));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 72 * 1u), pp_ai(20));
                break;
                case 6:
                    if (value == pp_ld_u8(data + 98 * 1u))
                        return;
                pp_st_u8(data + 98 * 1u, value);
                pp_st_u32(data + 92 * 1u, pp_pak_block_checksum(data + 96 * 1u, 12));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 92 * 1u), pp_ai(16));
                break;
                case 4:
                    if (value == pp_ld_u8(data + 114 * 1u))
                        return;
                pp_st_u8(data + 114 * 1u, value);
                pp_st_u32(data + 108 * 1u, pp_pak_block_checksum(data + 112 * 1u, 16));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 108 * 1u), pp_ai(20));
                break;
                case 5:
                    if (value == pp_ld_u8(data + 134 * 1u))
                        return;
                pp_st_u8(data + 134 * 1u, value);
                pp_st_u32(data + 128 * 1u, pp_pak_block_checksum(data + 132 * 1u, 8));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 128 * 1u), pp_ai(12));
                break;
            }
    }
}

PPRet pp_thunk_profile_colour_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_colour_set(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_colour_set = { "profile_colour_set", 0x800CDCACu, "ii", 'v', 32, pp_thunk_profile_colour_set, 'g' };
