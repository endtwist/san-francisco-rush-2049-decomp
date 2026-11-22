/*
 * snd_group_insert_sdir — MusyX: registers a group's sample directory.
 *
 * Calls dataInsertSDir() with the sample records and the sample base
 * translated by pp_hwTransAddr(); if that succeeds, takes a reference with
 * dataAddSampleReference() for each id in the 0xFFFF-terminated list `ids`.
 *
 * ROM: 0x80015228 (128 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
u32 pp_hwTransAddr(u32 address);
s32 pp_dataAddSampleReference(u16 id, SampleRecord *records);
s32 pp_dataInsertSDir(SampleRecord *records, u32 base);

void pp_snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records);

void pp_snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records)
{
    u16 id;
    if (pp_dataInsertSDir(records, pp_hwTransAddr(address))) {
        while ((id = mxr_be16(ids)) != 65535) {
            pp_dataAddSampleReference(id, records);
            ids += 2;
        }
    }
}

PPRet pp_thunk_snd_group_insert_sdir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_insert_sdir(mxr_ptr(a[0].v.i), a[1].v.i, mxr_ptr(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_snd_group_insert_sdir = { "snd_group_insert_sdir", 0x80015228u, "iii", 'v', 32, pp_thunk_snd_group_insert_sdir, 'g' };
