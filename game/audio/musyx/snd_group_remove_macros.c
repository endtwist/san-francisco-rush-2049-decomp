/*
 * snd_group_remove_macros — MusyX: drops a reference on each macro id in the
 * 0xFFFF-terminated list `ids` with pp_dataRemoveMacro().
 *
 * ROM: 0x800150C8 (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
s32 pp_dataRemoveMacro(u16 id);

void pp_snd_group_remove_macros(const u8 *ids);

void pp_snd_group_remove_macros(const u8 *ids)
{
    u16 id;
    id = mxr_be16(ids);
    while (id != 65535) {
        pp_dataRemoveMacro(id);
        ids += 2;
        id = mxr_be16(ids);
    }
}
