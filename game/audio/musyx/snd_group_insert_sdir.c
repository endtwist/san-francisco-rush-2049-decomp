/*
 * snd_group_insert_sdir — MusyX: registers a group's sample directory.
 *
 * Calls dataInsertSDir() with the sample records and the sample base
 * translated by pp_hwTransAddr(); if that succeeds, takes a reference with
 * dataAddSampleReference for each id in the 0xFFFF-terminated list `ids`.
 *
 * ROM: 0x80015228 (128 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records)
{
    u16 id;
    /* the directory stays in the group data, which the directory functions write (reference counts, data addresses) */
    if (pp_dataInsertSDir((u8 *)records, pp_hwTransAddr(address))) {
        while ((id = mxr_be16(ids)) != 0xFFFF) {
            pp_dataAddSampleReference(id, (u8 *)records);
            ids += 2;
        }
    }
}
