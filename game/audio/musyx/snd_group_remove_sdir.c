/*
 * snd_group_remove_sdir — MusyX: drops the sample references of a group.
 *
 * Calls pp_dataRemoveSampleReference() for each id in the 0xFFFF-terminated
 * list `ids`, from the last id back to the first.
 *
 * ROM: 0x800152A8 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
s32 pp_dataRemoveSampleReference(u16 id);

void pp_snd_group_remove_sdir(const u8 *ids);

void pp_snd_group_remove_sdir(const u8 *ids)
{
    s32 count = 0;
    s32 i;
    while (mxr_be16(ids + 2 * count) != 65535) {
        count++;
    }
    for (i = count - 1; i >= 0; i--) {
        pp_dataRemoveSampleReference(mxr_be16(ids + 2 * i));
    }
}
