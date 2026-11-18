/*
 * pak_note_block_checksum_update — rewrites the checksum of a pak note block.
 *
 * Locates the 76-byte block at offset 1780 of the object's resource data,
 * stores the checksum of its 72 payload bytes (from +4) in its first word and
 * marks the 76 bytes dirty with pak_note_mark_dirty. pak_block_checksum folds
 * the bytes into one value with an operation chosen by each byte's low three
 * bits: subtract, or, and, xor, multiply, divide, otherwise add.
 *
 * ROM: 0x800CD748 (80 bytes)  pak_note_block_checksum_update
 * ROM: 0x800B466C  pak_block_checksum
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "records.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_pak_note_block_checksum_update(u32 handle);

static /* format_string_parse @ 0x800B466C */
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

/* pak_note_block_checksum_update @ 0x800CD748 */
void pp_pak_note_block_checksum_update(u32 handle)
{
    {
        u32 record = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + 1780 * 1u;
        STR(ghost_49188, record, checksum, pp_pak_block_checksum(record + 4 * 1u, 72));
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/), record, 76);
    }
}

PPRet pp_thunk_pak_note_block_checksum_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_block_checksum_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_block_checksum_update = { "pak_note_block_checksum_update", 0x800CD748u, "i", 'v', 32, pp_thunk_pak_note_block_checksum_update, 'g' };
