/*
 * prompt_box_mode_clear — clears the mode of a player's active prompt box.
 *
 * Of the player's two prompt_boxes slots it takes the last one whose mode is nonzero and sets that to 0.
 *
 * ROM: 0x800DD45C (80 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void pp_prompt_box_mode_clear(s32 arg0)
{
    PromptBox *first, *second;

    first = &ARRAY_AT(prompt_boxes, arg0 * 2);        /* a player outside the four is a fault */
    second = &ARRAY_AT(prompt_boxes, arg0 * 2 + 1);
    if (second->mode != 0) {
        second->mode = 0;
    } else if (first->mode != 0) {
        first->mode = 0;
    }
}
