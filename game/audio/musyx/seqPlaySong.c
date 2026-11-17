/*
 * seqPlaySong — MusyX sequencer: starts a song by id.
 *
 * Looks for the pushed sound group with resource id `id` (stack count at
 * 0x80038390, pointers from 0x80038398) of type 0, then for the 132-byte
 * program entry with id `program_id` in its program table, and starts it
 * with seqStartPlay() using the group's two instrument banks. `unlocked` is
 * non-zero when the caller already holds the engine lock, otherwise the call
 * takes it. Returns the new sequence id, or -1 if the engine is not running
 * or the song or program is not found.
 *
 * ROM: 0x8001558C (348 bytes)
 */
#include "pp_rt.h"

s32 pp_seqPlaySong(u16 id, u16 program_id, u32 stream, u32 options, u8 unlocked);

s32 pp_seqPlaySong(u16 id, u16 program_id, u32 stream, u32 options, u8 unlocked)
{
    {
        s32 i;
        u32 resource;
        u32 bank_a;
        u32 bank_b;
        u32 program;
        s32 result;
        if (pp_ld_u8(0x8002C630u))
            {
                for (i = 0; i < pp_ld_s16(0x80038390u); i++)
                    {
                        resource = pp_ld_u32(0x80038398u + (u32)i * 4u);
                        if (pp_ld_u16(resource + 4 /*.id*/) == id)
                            {
                                if (pp_ld_u16(resource + 6 /*.type*/) == 0)
                                    {
                                        bank_a = resource + pp_ld_u32(resource + 28 /*.bank_a*/) * 1u + 8 * 1u;
                                        bank_b = resource + pp_ld_u32(resource + 32 /*.bank_b*/) * 1u + 8 * 1u;
                                        program = resource + pp_ld_u32(resource + 36 /*.programs*/) * 1u + 8 * 1u;
                                        for (; pp_ld_u16(program + 0 /*.id*/) != 65535; ({ u32 _o = program; program += 132u; _o; }))
                                            {
                                                if (pp_ld_u16(program + 0 /*.id*/) == program_id)
                                                    {
                                                        if (unlocked)
                                                            {
                                                                result = (s32)pp_call_i(0x800178B0u, "iiiii", "seqStartPlay", 5, pp_ai(bank_a), pp_ai(bank_b), pp_ai(program), pp_ai(stream), pp_ai(options));
                                                            }
                                                        else
                                                            {
                                                                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                                                                result = (s32)pp_call_i(0x800178B0u, "iiiii", "seqStartPlay", 5, pp_ai(bank_a), pp_ai(bank_b), pp_ai(program), pp_ai(stream), pp_ai(options));
                                                                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                                                            }
                                                        return result;
                                                    }
                                            }
                                    }
                                return -1;
                            }
                    }
            }
        return -1;
    }
}

PPRet pp_thunk_seqPlaySong(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_seqPlaySong((u16)a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_seqPlaySong = { "seqPlaySong", 0x8001558Cu, "iiiii", 'i', 32, pp_thunk_seqPlaySong, 'g' };
