/*
 * snd_group_insert_fx — MusyX: registers an SFX group's FX table.
 *
 * Reads the entry count from the start of `data` and calls dataInsertFX()
 * with the entries that follow the 4-byte header.
 *
 * ROM: 0x80015318 (48 bytes)
 */
#include "pp_rt.h"

void pp_snd_group_insert_fx(u16 id, u32 data);

void pp_snd_group_insert_fx(u16 id, u32 data)
{
    {
        u16 count;
        count = pp_ld_u16(data + 0 * 2u);
        data += 2 * 2u;
        (s32)pp_call_i(0x800164D0u, "iii", "dataInsertFX", 3, pp_ai(id), pp_ai(data), pp_ai(count));
    }
}

PPRet pp_thunk_snd_group_insert_fx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_fx((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_insert_fx = { "snd_group_insert_fx", 0x80015318u, "ii", 'v', 32, pp_thunk_snd_group_insert_fx, 'g' };
