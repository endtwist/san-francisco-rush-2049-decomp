/*
 * pad_process — per-frame processing of the four pads' raw state.
 *
 * For each port: a disconnected pad zeroes its raw sticks and resets its calibration range to 70; a connected pad copies its stick
 * bytes, optionally turns the stick into d-pad bits (beyond -56 / +57, when stick_dpad[port] is set), resets the range on the reset
 * bit (0x40000), and widens each axis range by 1 (up to 127) while the stick exceeds it. It stores the held word (pad_cur), the
 * newly pressed word, adds those presses to the latch, keeps the previous word (prev) and writes the normalised stick floats
 * (pad_sticks). The first call runs input_init.
 *
 * ROM: 0x800E7134 (676 bytes)
 */
#include <stdint.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_lock_ids.h"


void pp_input_init(void);
void pp_pad_process(void);
f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);   /* input/pad_stick_scale.c */

/* stores the held word of a pad (the reader is pad_buttons_cur in pad_homes.h): pad 2's word is the bytes of car_model_slots[2]
 * (active, marker, value), pad 3's the slot's data word */
static void pad_buttons_set(s32 pad, u32 value)
{
    switch (NAT_IDX(pad, 4)) {
    case 0:
        pad_cur[0].buttons = value;
        break;
    case 1:
        pad_cur[1].buttons = value;
        break;
    case 2:
        car_model_slots[2].active = (u8)(value >> 24);
        car_model_slots[2].marker = (u8)(value >> 16);
        car_model_slots[2].value = (u16)value;
        break;
    default:
        car_model_slots[2].data = (CarModelBuf *)(uintptr_t)value;   /* pad 3's word, kept in the pointer member that overlaps it */
        break;
    }
}

void pp_pad_process(void)
{
    s32 pad;

    if (init_done == 0)
        pp_input_init();
    nat_lock_take(NAT_LOCK_INPUT);
    for (pad = 0; pad < 4; pad++) {
        PadState *state = &pads[pad];
        stickb_t *raw = &stickb[pad];
        PadCalib *calib = &pad_calib[pad];
        s32 buttons = 0;
        s32 pressed;
        f32 y;

        if (state->connected == 0) {
            raw->x = 0;
            raw->y = 0;
            calib->x = 70;
            calib->y = 70;
        } else {
            buttons = (s32)state->buttons;
            raw->x = (s8)state->sx;
            raw->y = state->sy;
            if (stick_dpad[pad].enabled != 0) {
                if (raw->x < -56)
                    buttons = buttons | 4096;
                if (raw->x >= 57)
                    buttons = buttons | 8192;
                if (raw->y < -56)
                    buttons = buttons | 2048;
                if (raw->y >= 57)
                    buttons = buttons | 1024;
            }
            if (buttons & 262144) {
                calib->x = 70;
                calib->y = 70;
            }
            if ((calib->x < raw->x || raw->x < -calib->x) && calib->x < 127)
                calib->x = (s8)(calib->x + 1);
            if ((calib->y < raw->y || raw->y < -calib->y) && calib->y < 127)
                calib->y = (s8)(calib->y + 1);
        }
        pad_buttons_set(pad, (u32)buttons);
        pressed = ((s32)prev[pad].buttons ^ buttons) & buttons;
        latch[pad].buttons = latch[pad].buttons | (u32)pressed;
        prev[pad].buttons = (u32)buttons;
        pad_edge_now[pad] = (u32)pressed;
        pad_sticks[pad].x = pp_pad_stick_scale(1.0f, (f32)calib->x, raw->x);
        y = pp_pad_stick_scale(1.0f, (f32)calib->y, raw->y);
        pad_sticks[pad].y = y;
    }
    nat_lock_give(NAT_LOCK_INPUT);
}
