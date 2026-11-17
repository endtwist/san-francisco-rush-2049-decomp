/*
 * profile_circuit_commit — refreshes the checksum of one circuit record.
 *
 * Arguments are a profile handle and a record kind. The 28-byte record at
 * +1668 + kind * 28 gets its leading checksum word recomputed over the 24 bytes
 * that follow, and the whole record is marked dirty in the pak note.
 * Includes a private copy of pak_block_checksum (ROM 0x800B466C): a running
 * value updated per byte, the byte's low three bits choosing subtract, or,
 * and, xor, multiply, divide or add.
 *
 * ROM: 0x800CD6E0 (104 bytes)
 */
#include "pp_rt.h"

static u32 pp_pak_block_checksum(u32 data, u32 size);
void pp_profile_circuit_commit(u32 handle, u8 kind);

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
