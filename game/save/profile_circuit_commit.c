/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_dialog_close
 *   ROM addr : 0x800CD6E0   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_menu_records_a88/group.c (byte-matched; lock src/blob/groups/codex_menu_records_a88/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_circuit_commit.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_profile_circuit_commit(u32 handle, u8 kind);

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

/* menu_dialog_close @ 0x800CD6E0: mechanically ported by port.py */
void pp_profile_circuit_commit(u32 handle, u8 kind)
{
    {
        u32 record = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(kind * 28) * 1u + 1668 * 1u;
        pp_st_u32(record, pp_pak_block_checksum(record + 4 * 1u, 24));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record), pp_ai(28));
    }
}

PPRet pp_thunk_profile_circuit_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_circuit_commit(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_circuit_commit = { "profile_circuit_commit", 0x800CD6E0u, "ii", 'v', 32, pp_thunk_profile_circuit_commit, 'g' };
