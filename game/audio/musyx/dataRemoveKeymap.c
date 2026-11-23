/*
 * dataRemoveKeymap — MusyX: drops a reference on a keymap.
 *
 * Under the engine lock, decrements the keymap's reference count; when it
 * reaches 0 the entry is removed from the sorted table (keymap_table) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x800158D8 (308 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwEnableIrq(void);
void pp_hwDisableIrq(void);

s32 pp_dataRemoveKeymap(u16 id);

s32 pp_dataRemoveKeymap(u16 id)
{
    s32 i;
    s32 j;
    MX_CHECK_COUNT(data_registry.keymap_count, keymap_table);
    pp_hwDisableIrq();
    for (i = 0; i < data_registry.keymap_count && id != keymap_table[i].id; i++) {}
    if (i != data_registry.keymap_count) {
        keymap_table[i].references = (u16)(keymap_table[i].references - 1);
        if (keymap_table[i].references == 0) {
            for (j = i + 1; j < data_registry.keymap_count; j++) {
                keymap_table[j - 1] = keymap_table[j];
            }
            data_registry.keymap_count = data_registry.keymap_count - 1;
            pp_hwEnableIrq();
            return 1;
        }
    }
    pp_hwEnableIrq();
    return 0;
}
