/*
 * snd_group_insert_fx — MusyX: registers an SFX group's FX table.
 *
 * Reads the entry count from the start of `data` and calls dataInsertFX()
 * with the entries that follow the 4-byte header.
 *
 * ROM: 0x80015318 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_dataInsertFX(u16 id, FxDescriptor *descriptors, u16 count);

void pp_snd_group_insert_fx(u16 id, const u8 *data);

void pp_snd_group_insert_fx(u16 id, const u8 *data)
{
    u16 count;
    count = mxr_be16(data);
    data += 4;
    pp_dataInsertFX(id, data, count);
}

PPRet pp_thunk_snd_group_insert_fx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_fx((u16)a[0].v.i, mxr_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_snd_group_insert_fx = { "snd_group_insert_fx", 0x80015318u, "ii", 'v', 32, pp_thunk_snd_group_insert_fx, 'g' };
