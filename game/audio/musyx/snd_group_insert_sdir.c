/*
 * snd_group_insert_sdir — MusyX: registers a group's sample directory.
 *
 * Calls dataInsertSDir() with the sample records and the sample base
 * translated by hwTransAddr(); if that succeeds, takes a reference with
 * dataAddSampleReference() for each id in the 0xFFFF-terminated list `ids`.
 *
 * ROM: 0x80015228 (128 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_insert_sdir(u32 ids, u32 address, u32 records);

void pp_snd_group_insert_sdir(u32 ids, u32 address, u32 records)
{
    {
        u16 id;
        if ((s32)pp_call_i(0x8001605Cu, "ii", "dataInsertSDir", 2, pp_ai(records), pp_ai(pp_call_i(0x80014CACu, "i", "hwTransAddr", 1, pp_ai(address)))))
            {
                while ((id = pp_ld_u16(ids)) != 65535)
                    {
                        (s32)pp_call_i(0x800162ACu, "ii", "dataAddSampleReference", 2, pp_ai(pp_ld_u16(({ u32 _o = ids; ids += 2u; _o; }))), pp_ai(records));
                    }
            }
    }
}

PPRet pp_thunk_snd_group_insert_sdir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_sdir(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_insert_sdir = { "snd_group_insert_sdir", 0x80015228u, "iii", 'v', 32, pp_thunk_snd_group_insert_sdir, 'g' };
