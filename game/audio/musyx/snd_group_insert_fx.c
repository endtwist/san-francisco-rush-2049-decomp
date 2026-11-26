/*
 * snd_group_insert_fx — MusyX: registers an SFX group's FX table.
 *
 * Reads the entry count from the start of `data` and calls dataInsertFX
 * with the entries that follow the 4-byte header.
 *
 * ROM: 0x80015318 (48 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_snd_group_insert_fx(u16 id, const u8 *data)
{
    u16 count;
    count = mxr_be16(data);
    data += 4;
    pp_dataInsertFX(id, (u8 *)data, count);   /* the table stays in the group data, which dataInsertFX writes (the parameter byte of each descriptor) */
}
