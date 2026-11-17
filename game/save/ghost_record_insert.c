/*
 * ghost_record_insert — inserts a ghost record into the ghost table.
 *
 * `entry` is an 88-byte ghost header and `payload` the ghost data that
 * follows it (header.bytes long). The row of the table at 0x8012E6F8 is
 * chosen from the header's player and mode (a single row when the s8 at
 * 0x80156994 is 0). The row has u8 0x8013FECA slots of 44-byte records.
 * Scanning from slot 0, it finds the first slot holding a record of the same
 * player and mode whose score is not above the entry's; the entry goes into
 * the slot before it, and nothing is stored if that is before slot 0.
 * Slot 0's record is released, the records of slots 1 up to the insertion
 * slot move down one slot, and the new record gets the player, mode,
 * 13-byte name, 8-byte ident and score, plus a heap block holding the header
 * and payload with its offset, head and tail fields zeroed.
 * The static helper release_handle frees a heap block under the lock
 * message queue at 0x80152770; it has no ROM address of its own.
 *
 * ROM: 0x800CB748 (600 bytes)
 */
#include "pp_rt.h"

void pp_ghost_record_insert(u32 entry, u32 payload);
static void pp_release_handle(u32 address);

void pp_ghost_record_insert(u32 entry, u32 payload)
{
    {
        s32 i;
        u32 h;
        s32 j;
        s32 k;
        u32 row;
        if (pp_ld_s8(0x80156994u) == 0)
            {
                row = pp_ld_u32(0x8012E6F8u);
            }
        else
            {
                row = pp_ld_u32(0x8012E6F8u) + (u32)(((pp_ld_u8(entry + 7 /*Header88.mode*/) ? 6 : 0) + pp_ld_s8(entry + 6 /*Header88.player*/)) * 3) * 4u;
            }
        for (i = 0; i < pp_ld_u8(0x8013FECAu); i++)
            {
                h = pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/);
                if (h != 0 && pp_ld_s8(entry + 6 /*Header88.player*/) == pp_ld_s8(pp_ld_u32(h) + 6 /*Header88.player*/) && pp_ld_u8(entry + 7 /*Header88.mode*/) == pp_ld_u8(pp_ld_u32(h) + 7 /*Header88.mode*/) && !(pp_ld_f32(entry + 56 /*Header88.score*/) < pp_ld_f32(pp_ld_u32(h) + 56 /*Header88.score*/)))
                    {
                        break;
                    }
            }
        i--;
        if (i >= 0)
            {
                if (pp_ld_u32(pp_ld_u32(row + 0 * 4u) + 40 /*Record44.handle*/) != 0)
                    {
                        pp_release_handle(pp_ld_u32(pp_ld_u32(row + 0 * 4u) + 40 /*Record44.handle*/));
                    }
                if (i > 0)
                    {
                        pp_call_i(0x800A47C0u, "iii", "memmove", 3, pp_ai(pp_ld_u32(row + 0 * 4u)), pp_ai(pp_ld_u32(row + 1 * 4u)), pp_ai((u32)i * 44u));
                    }
                pp_st_s8(pp_ld_u32(row + (u32)i * 4u) + 8 /*Record44.player*/, pp_ld_s8(entry + 6 /*Header88.player*/));
                pp_st_u8(pp_ld_u32(row + (u32)i * 4u) + 9 /*Record44.mode*/, pp_ld_u8(entry + 7 /*Header88.mode*/));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(row + (u32)i * 4u) + 10 /*Record44.name*/), pp_ai(entry + 22 /*Header88.name*/), pp_ai(13));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(row + (u32)i * 4u) + 24 /*Record44.ident*/), pp_ai(entry + 40 /*Header88.ident*/), pp_ai(8));
                pp_st_f32(pp_ld_u32(row + (u32)i * 4u) + 32 /*Record44.score*/, pp_ld_f32(entry + 56 /*Header88.score*/));
                pp_st_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/, pp_call_i(0x800974ECu, "ii", "heap_handle_alloc", 2, pp_ai(0), pp_ai((u32)(s32)(pp_ld_u32(entry + 60 /*Header88.bytes*/) + 88u))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/))), pp_ai(entry), pp_ai(88u));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 88u * 1u), pp_ai(payload), pp_ai(pp_ld_u32(entry + 60 /*Header88.bytes*/)));
                pp_st_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 76 /*Header88.offset*/, 0);
                pp_st_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 84 /*Header88.tail*/, 0);
                pp_st_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 80 /*Header88.head*/, pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 84 /*Header88.tail*/));
            }
    }
}

PPRet pp_thunk_ghost_record_insert(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_record_insert(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_record_insert = { "ghost_record_insert", 0x800CB748u, "ii", 'v', 32, pp_thunk_ghost_record_insert, 'g' };

static
void pp_release_handle(u32 address)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(address), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}
