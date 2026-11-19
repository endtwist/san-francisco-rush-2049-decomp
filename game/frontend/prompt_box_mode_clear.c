/*
 * prompt_box_mode_clear — clears the mode of a player's active prompt box.
 *
 * Of the two 44-byte slots of the player (0x80153FD8 + 88 * player) it takes the last one whose mode word (+20) is nonzero and sets that to 0.
 *
 * ROM: 0x800DD45C (80 bytes)
 * Native: the 88-byte player record of arr_80153FD8 holds two 44-byte slots: slot 0 is the generated member mode_vj_mode, slot 1 the extension member slot1_mode (heap_types.spec). A player outside the four records is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_prompt_box_mode_clear(s32 arg0);

void pp_prompt_box_mode_clear(s32 arg0)
{
    PromptBox *first, *second;

    first = &NAT_AT(prompt_boxes, arg0 * 2);        /* a player outside the four is a fault */
    second = &NAT_AT(prompt_boxes, arg0 * 2 + 1);
    if (second->mode != 0) {
        second->mode = 0;
    } else if (first->mode != 0) {
        first->mode = 0;
    }
}

PPRet pp_thunk_prompt_box_mode_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_mode_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_mode_clear = { "prompt_box_mode_clear", 0x800DD45Cu, "i", 'v', 32, pp_thunk_prompt_box_mode_clear, 'g' };
