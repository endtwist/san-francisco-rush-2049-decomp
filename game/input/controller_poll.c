/*
 * controller_poll — takes the game-side snapshot of the pad state and generates button auto-repeat.
 *
 * Takes the input mutex (queue 0x801497A8). Refreshes the last-input tick when requested. Clears the ANY words
 * (any_cur held, any_edge pressed, any_repeat repeat). While the suppress counter (u8 suppress) is nonzero it counts
 * down and zeroes all game-side pad words and sticks. Otherwise, per port: scales the raw stick bytes by the
 * calibration range into pad_axes, copies the held word to p1_cur_words and the press latch
 * (latch) to 0x80156998 and clears the latch, then for each button bit but START sets a repeat pulse when the
 * bit is first held or has been held for 0.2 s since its last pulse. Ports enabled by or_enable are ORed into
 * the ANY words.
 *
 * ROM: 0x800C95DC (928 bytes)
 *
 * Native: the per-pad words are the arrays of the model (pad_calib, stickb, prev, latch, repeat, p1_cur_words, pad_axes, pad_repeat_ts, or_enable); the mutex is
 * the queue word of object_tree_chunk_word. A pad index is bounded by the four pads of the loop.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_lock_ids.h"
#include "rom_calls.h"
#include "input/input.h"

void pp_controller_poll(void);
static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);

void pp_controller_poll(void)
{
    s32 i;
    s32 b;
    s32 held;
    u32 mask;
    s32 connected;
    f32 repeat_time;
    f32 x;

    nat_lock_take(NAT_LOCK_INPUT);
    if (reset_last != 0) {
        reset_last = 0;
        last_input = sched.retrace_count;
    }
    any_cur = 0;
    any_repeat = 0;
    any_edge = 0;
    if (suppress != 0) {
        suppress = (u8)(suppress - 1);
        for (i = 0; i < 4; i++) {
            latch[i].buttons = 0;
            pad_axes[i].v = 0.0f;
            pad_axes[i].h = 0.0f;
            repeat[i].buttons = 0;
            p1_cur_words[i] = 0;
            pad_edge_latched[i] = 0;
        }
        nat_lock_give(NAT_LOCK_INPUT);
        return;
    }
    repeat_time = repeat_sec;
    for (i = 0; i < 4; i++) {
        x = pp_pad_stick_scale(1.0f, (f32)pad_calib[i].x, stickb[i].x);
        pad_axes[i].v = pp_pad_stick_scale(1.0f, (f32)pad_calib[i].y, stickb[i].y);
        pad_axes[i].h = x;
        p1_cur_words[i] = prev[i].buttons;
        held = (s32)p1_cur_words[i];
        pad_edge_latched[i] = latch[i].buttons;
        latch[i].buttons = 0;
        repeat[i].buttons = 0;
        if (held != 0)
            last_input = sched.retrace_count;
        connected = or_enable[i].enabled;
        if (connected) {
            any_edge |= pad_edge_latched[i];
            any_cur |= (u32)held;
        }
        for (b = 1; b < 32; b++) {
            u32 *stamp = &pad_repeat_ts[i].ts[b];
            mask = 1u << b;
            if ((u32)held & mask) {
                if (*stamp == 0 || (u32)pp_f2i_s32(repeat_time * ticks_per_sec) < (u32)sched.retrace_count - *stamp) {
                    repeat[i].buttons |= mask;
                    *stamp = (u32)sched.retrace_count;
                }
            } else {
                *stamp = 0;
            }
        }
        if (connected)
            any_repeat |= repeat[i].buttons;
    }
    nat_lock_give(NAT_LOCK_INPUT);
}

static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw)
{
    f32 v = ((f32)raw * range) / calib;

    if (v < -range)
        v = -range;
    else if (range < v)
        v = range;
    return v;
}
