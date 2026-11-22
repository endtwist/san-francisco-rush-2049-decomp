/*
 * snd_group_remove_curves — MusyX: drops a reference on each curve id in the
 * 0xFFFF-terminated list `ids` with pp_dataRemoveCurve().
 *
 * ROM: 0x80015120 (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_dataRemoveCurve(u16 id);

void pp_snd_group_remove_curves(const u8 *ids);

void pp_snd_group_remove_curves(const u8 *ids)
{
    u16 id;
    id = mxr_be16(ids);
    while (id != 65535) {
        pp_dataRemoveCurve(id);
        ids += 2;
        id = mxr_be16(ids);
    }
}

PPRet pp_thunk_snd_group_remove_curves(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_curves(mxr_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_snd_group_remove_curves = { "snd_group_remove_curves", 0x80015120u, "i", 'v', 32, pp_thunk_snd_group_remove_curves, 'g' };
