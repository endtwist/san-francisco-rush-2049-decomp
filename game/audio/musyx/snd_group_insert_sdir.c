/*
 * snd_group_insert_sdir — MusyX: registers a group's sample directory.
 *
 * Calls dataInsertSDir() with the sample records and the sample base
 * translated by hwTransAddr(); if that succeeds, takes a reference with
 * dataAddSampleReference for each id in the 0xFFFF-terminated list `ids`.
 *
 * ROM: 0x80015228 (128 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records)
{
    u16 id;
    /* the directory stays in the group data, which the directory functions write (reference counts, data addresses) */
    if (dataInsertSDir((u8 *)records, hwTransAddr(address))) {
        while ((id = mxr_be16(ids)) != 0xFFFF) {
            dataAddSampleReference(id, (u8 *)records);
            ids += 2;
        }
    }
}
