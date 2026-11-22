/*
 * prompt_box_toggle_enable — handles left/right and A on a prompt box slot.
 *
 * For slot arg1 of player arg0 (0x80153FD8 + 88 * player + 44 * slot): left or right (bits 0x400, 0x800 of the pressed word +32) flip the slot's enable byte (+1) and make the pad sound; A (bit 2) plays
 * sound 37 and sets the slot's first byte to 1.
 *
 * ROM: 0x800DCD58 (156 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_menu_input_sound_leftright(s32 arg0);

void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1);

/* The 88-byte player record of prompt_boxes holds two 44-byte slots (as in prompt_box_mark_done): arg0 * 2 + arg1 is the flat slot
 * number, a slot outside the eight is a fault. */
void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1)
{
    PromptBox *box = &NAT_AT(prompt_boxes, arg0 * 2 + arg1);

    if (box->unk_20 & 3072) {
        pp_menu_input_sound_leftright(box->unk_20);
        box->enabled = (s8)!box->enabled;
    }
    if (box->unk_20 & 2) {
        pp_snd_play(37, 0, 1, 0u);
        box->busy = 1;
    }
}

PPRet pp_thunk_prompt_box_toggle_enable(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_toggle_enable((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_toggle_enable = { "prompt_box_toggle_enable", 0x800DCD58u, "ii", 'v', 32, pp_thunk_prompt_box_toggle_enable, 'g' };
