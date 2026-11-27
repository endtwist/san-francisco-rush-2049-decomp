/*
 * res_models_mirror_apply — flips a slot's model winding to match the mirror flag.
 *
 * If the slot has object tables and its mode differs from the mirror flag, it walks every model of
 * the slot (the loader's NlModel records, found through model_tabs[index]) and, for the four
 * levels of each model, traverses the level's display list with display_list_traverse, which
 * swaps vertex indices of triangle commands (dl_tri_winding_flip is the command handler; a level
 * the loader left without a list but with a word in its slot passes that word). The list goes by
 * its N64 address: the bytes the renderer draws are the words of the memory view (res_slot_fixup.c),
 * not the loader's copy NlModelLevel.dl points into. It then stores the flag as the slot's mode.
 * The debug hook is called first, as in the original.
 *
 * ROM: 0x800965BC (284 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include <stdlib.h>

typedef s32 (*DlCommandFn)(u8 *command);

void pp_res_debug_hook(s32 slot, s32 flag_a, s32 flag_b);
void pp_res_models_mirror_apply(s32 index);
void display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, DlCommandFn cb);   /* render/display_list_traverse.c */
s32 dl_tri_winding_flip(u8 *command);                                                    /* render/dl_tri_winding_flip.c */

/* The N64 address of the display list of level `k` of a model: the list itself, or the verbatim word of an unused level (0: none). */
static u32 level_list(const NlModel *m, int k)
{
    if (m->level[k].dl != NULL)
        return nat_map_n64(m->level[k].dl);
    return m->level[k].raw_dl;
}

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
                    u32 list = level_list(&m[i], j);
                    if (list != 0)
                        display_list_traverse(list, 0, 0, 2, dl_tri_winding_flip);
                }
            }
            slot->mode = (u8)(mirror_b.mirrored != 0);
        }
    }
}
