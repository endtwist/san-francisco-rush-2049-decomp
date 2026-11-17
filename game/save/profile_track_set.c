/*
 * profile_track_set — stores the track for a game mode and makes it the current mode.
 *
 * Arguments are a profile handle, a mode selector and a track value. The track
 * byte is +76 for selectors 0-2, +96 for 6, +112 for 4 and +132 for 5; other
 * selectors return at once. If the byte differs it is written, the block's
 * checksum word is recomputed (over 16, 12, 16 or 8 bytes) and the block marked
 * dirty in the pak note (20, 16, 20 or 12 bytes). In every handled case the
 * selector is then stored as the profile's mode byte at +71 through
 * object_byte71_set_sync.
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 *
 * ROM: 0x800CDAE0 (348 bytes)
 */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_profile_track_set(u32 handle, s32 selector, u8 value);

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

void pp_profile_track_set(u32 handle, s32 selector, u8 value)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        switch (selector)
            {
                case 0:
                    case 1:
                        case 2:
                            if (value == pp_ld_u8(data + 76 * 1u))
                                break;
                pp_st_u8(data + 76 * 1u, value);
                pp_st_u32(data + 72 * 1u, pp_pak_block_checksum(data + 76 * 1u, 16));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 72 * 1u), pp_ai(20));
                break;
                case 6:
                    if (value == pp_ld_u8(data + 96 * 1u))
                        break;
                pp_st_u8(data + 96 * 1u, value);
                pp_st_u32(data + 92 * 1u, pp_pak_block_checksum(data + 96 * 1u, 12));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 92 * 1u), pp_ai(16));
                break;
                case 4:
                    if (value == pp_ld_u8(data + 112 * 1u))
                        break;
                pp_st_u8(data + 112 * 1u, value);
                pp_st_u32(data + 108 * 1u, pp_pak_block_checksum(data + 112 * 1u, 16));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 108 * 1u), pp_ai(20));
                break;
                case 5:
                    if (value == pp_ld_u8(data + 132 * 1u))
                        break;
                pp_st_u8(data + 132 * 1u, value);
                pp_st_u32(data + 128 * 1u, pp_pak_block_checksum(data + 132 * 1u, 8));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(data + 128 * 1u), pp_ai(12));
                break;
                default:
                    return;
            }
        pp_call_v(0x800CDA90u, "ii", "object_byte71_set_sync", 2, pp_ai(handle), pp_ai((u32)selector));
    }
}

PPRet pp_thunk_profile_track_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_track_set(a[0].v.i, (s32)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_set = { "profile_track_set", 0x800CDAE0u, "iii", 'v', 32, pp_thunk_profile_track_set, 'g' };
