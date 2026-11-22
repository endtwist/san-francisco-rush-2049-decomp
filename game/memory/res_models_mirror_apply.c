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
 * Native: the slot is arr_80156D38[index] (checked), the models are the loader's NlModel records (88-byte OBHD records, four levels each) found through model_tabs[index], whose address word stays an address value (nat_map_host); the display lists are walked by the native display_list_traverse with dl_tri_winding_flip as the command handler (a level the loader left without a list but with a word in its slot passes that word's host mapping); the debug hook (res_debug_hook @ 0x80096288) is called first, as in the original.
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
                    u8 *list = level_list(&m[i], j);
                    if (list != NULL)
                        display_list_traverse(list, 0, 0, 2, dl_tri_winding_flip);
                }
            }
            slot->mode = (u8)(mirror_b.unk_0_0 != 0);
        }
    }
}

PPRet pp_thunk_res_models_mirror_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 index = (s32)a[0].v.i;
    NlModel *models = NULL;
    u32 base = 0;
    s32 count = 0;
    /* The models of a slot are loader objects at their N64 addresses. A state imported from an image has them as plain words: when the flip will run, the thunk makes the records the loader would have (display list address, or the verbatim word of an unused level) and lets the address map resolve the slot's model table to them. */
    if (index >= 0 && index < 64 && arr_80156D38[index].loaded_3 != 0 && arr_80156D38[index].mode != (mirror_b.unk_0_0 != 0) && model_tabs[index].count > 0) {
        base = model_tabs[index].ptr ? nat_map_n64(model_tabs[index].ptr) : 0;
        count = model_tabs[index].count > 8192 ? 8192 : model_tabs[index].count;
        models = (NlModel *)calloc((size_t)count, sizeof *models);
        for (s32 i = 0; i < count; i++)
            for (int k = 0; k < 4; k++) {
                u32 w = nat_peek_u32(base + 88u * (u32)i + 32u + 16u * (u32)k);
                models[i].level[k].dl = w != 0 ? (u8 *)nat_map_host(w) : NULL;
                models[i].level[k].raw_dl = w;
            }
        nat_foreign_add(base, 88u * (u32)count, models, (u32)count * (u32)sizeof *models, 88u, (u32)sizeof *models, "models");
        model_tabs[index].ptr = models;      /* the table word points at the records the loader would have made */
    }
    pp_res_models_mirror_apply(index);
    if (models != NULL) {
        nat_foreign_remove(models);
        model_tabs[index].ptr = (NlModel *)nat_map_host(base);   /* back to the word the image holds */
        free(models);
    }
    return r;
}
const PPPortInfo pp_info_res_models_mirror_apply = { "res_models_mirror_apply", 0x800965BCu, "i", 'v', 32, pp_thunk_res_models_mirror_apply, 'g' };
