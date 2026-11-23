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
 * Native: the slot is res_slots[index] (checked), the models are the loader's NlModel records (88-byte OBHD records, four levels each) found through model_tabs[index], whose address word stays an address value (nat_map_host); the display lists are walked by the native display_list_traverse with dl_tri_winding_flip as the command handler (a level the loader left without a list but with a word in its slot passes that word's host mapping); the debug hook (res_debug_hook @ 0x80096288) is called first, as in the original.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include <stdlib.h>

typedef s32 (*DlCommandFn)(u8 *command);

void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
void pp_res_models_mirror_apply(s32 index);
void display_list_traverse(u8 *dl, u32 match, u32 replace, s32 flags, DlCommandFn cb);   /* render/display_list_traverse.c */
s32 dl_tri_winding_flip(u8 *command);                                                    /* render/dl_tri_winding_flip.c */

/* The display list of level `k` of a model: the list itself, or the list the verbatim word of an unused level names (NULL: none). */
static u8 *level_list(const NlModel *m, int k)
{
    if (m->level[k].dl != NULL)
        return m->level[k].dl;
    return m->level[k].raw_dl != 0 ? (u8 *)nat_map_host(m->level[k].raw_dl) : NULL;
}

/* When slot `index` is loaded and its mode byte differs from the mirror flag, runs the winding flip over the display list of every level of every model of the slot and stores the flag as the slot's mode. */
void pp_res_models_mirror_apply(s32 index)
{
    ResSlot *slot = &NAT_AT(res_slots, index);
    model_tabs_t *tab = &NAT_AT(model_tabs, index);
    const NlModel *m;
    s32 i;
    s32 j;
    pp_res_debug_hook(index, 1, 1);
    if (slot->has_object_tables != 0) {
        if (slot->mode != (mirror_b.mirrored != 0)) {
            m = tab->ptr;
            for (i = 0; i < tab->count; i++) {
                for (j = 0; j < 4; j++) {
                    u8 *list = level_list(&m[i], j);
                    if (list != NULL)
                        display_list_traverse(list, 0, 0, 2, dl_tri_winding_flip);
                }
            }
            slot->mode = (u8)(mirror_b.mirrored != 0);
        }
    }
}
