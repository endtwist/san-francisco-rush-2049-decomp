/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_note_block_checksum_update
 *   ROM addr : 0x800CD748   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_records_a88/group.c (byte-matched; lock src/blob/groups/codex_menu_records_a88/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/pak_note_block_checksum_update.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_pak_note_block_checksum_update(u32 handle);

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

/* pak_note_block_checksum_update @ 0x800CD748: mechanically ported by port.py */
void pp_pak_note_block_checksum_update(u32 handle)
{
    {
        u32 record = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + 1780 * 1u;
        pp_st_u32(record, pp_pak_block_checksum(record + 4 * 1u, 72));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record), pp_ai(76));
    }
}

PPRet pp_thunk_pak_note_block_checksum_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_block_checksum_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_block_checksum_update = { "pak_note_block_checksum_update", 0x800CD748u, "i", 'v', 32, pp_thunk_pak_note_block_checksum_update, 'g' };
