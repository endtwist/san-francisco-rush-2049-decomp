/*
 * dataInsertKeymap — MusyX: registers a keymap, or takes another reference
 * on one.
 *
 * Keeps the keymap table (count 0x8003C610, 8-byte {payload, id, references}
 * entries at 0x8003C618, at most 2048) sorted by id under the engine lock. A
 * new id is inserted with one reference and the call returns 1; an id
 * already present has its reference count incremented and returns 0, as does
 * a full table.
 *
 * ROM: 0x80015720 (440 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataInsertKeymap(u16 id, const u8 *payload);

s32 pp_dataInsertKeymap(u16 id, const u8 *payload)
{
    s32 i;
    s32 j;
    pp_hwDisableIrq();
    for (i = 0; i < data_registry.keymap_count && keymap_table[i].id < id; i++) {}
    if (i < data_registry.keymap_count) {
        if (keymap_table[i].id != id) {
            if (data_registry.keymap_count < 2048) {
                MX_CHECK(data_registry.keymap_count, keymap_table);
                for (j = data_registry.keymap_count - 1; j >= i; j--) {
                    keymap_table[j + 1] = keymap_table[j];
                }
                data_registry.keymap_count = data_registry.keymap_count + 1;
            } else {
                pp_hwEnableIrq();
                return 0;
            }
        } else {
            keymap_table[i].references = (u16)(keymap_table[i].references + 1);
            pp_hwEnableIrq();
            return 0;
        }
    } else {
        if (data_registry.keymap_count < 2048) {
            MX_CHECK(data_registry.keymap_count, keymap_table);
            data_registry.keymap_count = data_registry.keymap_count + 1;
        } else {
            pp_hwEnableIrq();
            return 0;
        }
    }
    keymap_table[i].payload = (void *)payload;
    keymap_table[i].id = id;
    keymap_table[i].references = 1;
    pp_hwEnableIrq();
    return 1;
}

PPRet pp_thunk_dataInsertKeymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertKeymap((u16)a[0].v.i, mxr_from(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_dataInsertKeymap = { "dataInsertKeymap", 0x80015720u, "ii", 'i', 32, pp_thunk_dataInsertKeymap, 'g' };
