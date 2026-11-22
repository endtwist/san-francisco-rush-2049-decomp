/*
 * res_models_mirror_apply — flips a slot's model winding to match the mirror flag.
 *
 * If the slot is loaded (byte +3) and its mode byte (+4) differs from the mirror
 * flag at 0x80140A04, it walks every model of the slot (88 bytes each, count
 * and pointer in the table at 0x801161F4) and, for the four parts of each model,
 * traverses the part's display list with the callback at 0x8008AD6C
 * (display_list_traverse), which swaps vertex indices of triangle commands. It
 * then stores the flag as the slot's mode byte.
 *
 * ROM: 0x800965BC (284 bytes)
 * Native: the slot is arr_80156D38[index] (checked), the models are the loader's NlModel records (88-byte OBHD records, four levels each) found through model_tabs[index], whose address word stays an address value (nat_map_host); the traversal of a display list keeps going through the registry (display_list_traverse) on the list's address until that unit is converted; the debug hook (res_debug_hook @ 0x80096288) is called first, as in the original, and stays a registry call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include <stdlib.h>
#include "rom_calls.h"

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_res_models_mirror_apply(s32 index);

/* The N64 address of the display list of level `k` of a model: the list's own address, or the verbatim word of an unused level. */
static u32 level_list(const NlModel *m, int k)
{
    return m->level[k].dl != NULL ? nat_map_n64(m->level[k].dl) : m->level[k].raw_dl;
}

/* When slot `index` is loaded and its mode byte differs from the mirror flag, runs the winding flip over the display list of every level of every model of the slot and stores the flag as the slot's mode. */
void pp_res_models_mirror_apply(s32 index)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, index);
    model_tabs_t *tab = &NAT_AT(model_tabs, index);
    const NlModel *m;
    s32 i;
    s32 j;
    pp_res_debug_hook(index, 1, 1);
    if (slot->loaded_3 != 0) {
        if (slot->mode != (mirror_b.unk_0_0 != 0)) {
            m = tab->ptr;
            for (i = 0; i < tab->count; i++) {
                for (j = 0; j < 4; j++) {
                    if (level_list(&m[i], j) != 0)
                        display_list_traverse(level_list(&m[i], j), 0, 0, 2, 0x8008AD6Cu);
                }
            }
            slot->mode = (u8)(mirror_b.unk_0_0 != 0);
        }
    }
}
