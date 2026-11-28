/*
 * prompt_box_mark_done — marks a prompt box slot as answered when a button was pressed.
 *
 * Slot arg2 of player arg1 (prompt_boxes: two slots per player). When the slot's edge word has any of bits 0 to 2 (A, B, START) it consumes the press
 * (menu_input_sound_play) and sets the slot's busy flag.
 *
 * ROM: 0x800DCCE0 (112 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
void pp_menu_input_sound_play(s32 arg0);

void pp_prompt_box_mark_done(s32 arg1, s32 arg2)
{
    s32 flat = arg1 * 2 + arg2;     /* slot number over the 4 players x 2 slots */
    PromptBox *box;
    s32 v;

    box = &ARRAY_AT(prompt_boxes, flat);     /* a slot outside the eight is a fault */
    v = box->edge;
    if ((v & 7) != 0) {
        pp_menu_input_sound_play(v);
        box->busy = 1;
    }
}
