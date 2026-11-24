/*
 * prompt_box_toggle_enable — handles left/right and A on a prompt box slot.
 *
 * For slot arg1 of player arg0 (prompt_boxes[arg0 * 2 + arg1]): left or right (bits 0x400 and 0x800 of the slot's edge word) flip its enabled flag and
 * make the pad sound; A (bit 2) plays sound 37 and sets the busy flag.
 *
 * ROM: 0x800DCD58 (156 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_menu_input_sound_leftright(s32 arg0);

/* prompt_boxes holds two slots per player (as in prompt_box_mark_done): arg0 * 2 + arg1 is the flat slot number, a slot outside the eight is a fault. */
void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1)
{
    PromptBox *box = &NAT_AT(prompt_boxes, arg0 * 2 + arg1);

    if (box->edge & 3072) {
        pp_menu_input_sound_leftright(box->edge);
        box->enabled = (s8)!box->enabled;
    }
    if (box->edge & 2) {
        pp_snd_play(37, 0, 1, 0u);
        box->busy = 1;
    }
}
