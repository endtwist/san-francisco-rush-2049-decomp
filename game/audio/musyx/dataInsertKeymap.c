/*
 * dataInsertKeymap — MusyX: registers a keymap, or takes another reference
 * on one.
 *
 * Keeps the keymap table (keymap_table, keymap_count entries of {payload,
 * id, references}, at most 2048) sorted by id under the engine lock. A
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
