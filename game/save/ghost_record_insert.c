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
#include "state.h"
#include "rom_calls.h"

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
                row = LD(g_ghost.slot_table);
            }
        else
            {
                row = LD(g_ghost.slot_table) + (u32)(((pp_ld_u8(entry + 7 /*Header88.mode*/) ? 6 : 0) + pp_ld_s8(entry + 6 /*Header88.player*/)) * 3) * 4u;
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
                        rom_memmove(pp_ld_u32(row + 0 * 4u), pp_ld_u32(row + 1 * 4u), (u32)i * 44u);
                    }
                pp_st_s8(pp_ld_u32(row + (u32)i * 4u) + 8 /*Record44.player*/, pp_ld_s8(entry + 6 /*Header88.player*/));
                pp_st_u8(pp_ld_u32(row + (u32)i * 4u) + 9 /*Record44.mode*/, pp_ld_u8(entry + 7 /*Header88.mode*/));
                rom_memcpy(pp_ld_u32(row + (u32)i * 4u) + 10 /*Record44.name*/, entry + 22 /*Header88.name*/, 13);
                rom_memcpy(pp_ld_u32(row + (u32)i * 4u) + 24 /*Record44.ident*/, entry + 40 /*Header88.ident*/, 8);
                pp_st_f32(pp_ld_u32(row + (u32)i * 4u) + 32 /*Record44.score*/, pp_ld_f32(entry + 56 /*Header88.score*/));
                pp_st_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/, heap_handle_alloc(0, (s32)(pp_ld_u32(entry + 60 /*Header88.bytes*/) + 88u)));
                rom_memcpy(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)), entry, 88u);
                rom_memcpy(pp_ld_u32(pp_ld_u32(pp_ld_u32(row + (u32)i * 4u) + 40 /*Record44.handle*/)) + 88u * 1u, payload, pp_ld_u32(entry + 60 /*Header88.bytes*/));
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
        rom_osRecvMesg(0x80152770u, 0, 1);
        heap_free(address, 0);
        rom_osSendMesg(0x80152770u, 0, 0);
    }
}
