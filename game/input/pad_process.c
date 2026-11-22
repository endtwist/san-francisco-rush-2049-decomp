/*
 * pad_process — per-frame processing of the four pads' raw state.
 *
 * For each port: a disconnected pad zeroes its raw sticks and resets its calibration range to 70; a connected pad copies its
 * stick bytes, optionally turns the stick into d-pad bits (beyond -56 / +57, when 0x80149B74[port] is set), resets the range
 * on the reset bit (0x40000), and widens each axis range by 1 (up to 127) while the stick exceeds it. It stores the held word
 * (0x8013FED0), the newly pressed word (0x801403C0), adds those presses to the latch (0x80149B10), keeps the previous word
 * (0x80149B30) and writes the normalised stick floats (0x80140620, x then y per port). The file carries static copies of
 * input_init, controller_poll and pad_stick_scale.
 *
 * ROM: 0x800E7134 (676 bytes)
 *
 * Native: the pad records are pads[4] (PadState: connected, buttons, the two stick bytes), the raw sticks stickb[4], the calibration
 * pad_calib[4], the held words pad_cur[] (pads 2 and 3 live in car_model_slots[2], see pad_homes.h; here they are written), the
 * press words edge_801403C0[4], latch[4], prev[4] and the stick floats pad_sticks[4]. The file's copies of input_init,
 * controller_poll and pad_stick_scale are the converted functions pp_input_init (input_init.c) and pp_controller_poll
 * (controller_poll.c), called directly; the mutex is a queue object whose OS calls keep their ROM addresses.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_lock_ids.h"
#include "rom_calls.h"

#undef pad_process   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void pp_input_init(void);
void pp_pad_process(void);

static f32 pad_stick_scale(f32 range, f32 calib, s32 raw)
{
    f32 v = ((f32)raw * range) / calib;

    if (v < -range)
        v = -range;
    else if (range < v)
        v = range;
    return v;
}

/* the held word of a pad, 0x8013FED0 + 4 * pad (the reader is pad_buttons_cur in pad_homes.h): pad 2's word is the bytes of
 * car_model_slots[2] (active, marker, value), pad 3's the slot's data word (a pointer member in the model: the value is a token) */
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
        car_model_slots[2].data = nat_map_host(value);
        break;
    }
}

/* pad_process @ 0x800E7134: per pad, the raw state into the game's words; calibration, d-pad bits from the stick, presses */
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
            raw->raw_x_0 = 0;
            raw->raw_y = 0;
            calib->x = 70;
            calib->y = 70;
        } else {
            buttons = (s32)state->buttons;
            raw->raw_x_0 = (s8)state->sx;
            raw->raw_y = state->sy;
            if (stick_dpad[pad].enabled != 0) {
                if (raw->raw_x_0 < -56)
                    buttons = buttons | 4096;
                if (raw->raw_x_0 >= 57)
                    buttons = buttons | 8192;
                if (raw->raw_y < -56)
                    buttons = buttons | 2048;
                if (raw->raw_y >= 57)
                    buttons = buttons | 1024;
            }
            if (buttons & 262144) {
                calib->x = 70;
                calib->y = 70;
            }
            if ((calib->x < raw->raw_x_0 || raw->raw_x_0 < -calib->x) && calib->x < 127)
                calib->x = (s8)(calib->x + 1);
            if ((calib->y < raw->raw_y || raw->raw_y < -calib->y) && calib->y < 127)   /* b15g fix: y range byte +1 (ROM 0x800E72D8..0x800E731C) */
                calib->y = (s8)(calib->y + 1);
        }
        pad_buttons_set(pad, (u32)buttons);
        pressed = ((s32)prev[pad].buttons ^ buttons) & buttons;
        latch[pad].buttons = latch[pad].buttons | (u32)pressed;
        prev[pad].buttons = (u32)buttons;
        edge_801403C0[pad] = (u32)pressed;
        pad_sticks[pad].x = pad_stick_scale(1.0f, (f32)calib->x, raw->raw_x_0);
        y = pad_stick_scale(1.0f, (f32)calib->y, raw->raw_y);
        pad_sticks[pad].y = y;
    }
    nat_lock_give(NAT_LOCK_INPUT);
}

PPRet pp_thunk_pad_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pad_process();
    return r;
}
const PPPortInfo pp_info_pad_process = { "pad_process", 0x800E7134u, "", 'v', 32, pp_thunk_pad_process, 'g' };
