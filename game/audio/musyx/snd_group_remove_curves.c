/*
 * snd_group_remove_curves — MusyX: drops a reference on each curve id in the
 * 0xFFFF-terminated list `ids` with pp_dataRemoveCurve().
 *
 * ROM: 0x80015120 (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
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
