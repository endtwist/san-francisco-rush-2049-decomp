/*
 * controller_poll — takes the game-side snapshot of the pad state and generates button auto-repeat.
 *
 * Takes the input mutex (queue 0x801497A8). Refreshes the last-input tick (0x80111958) when requested. Clears the ANY words
 * (0x80156944 held, 0x8015694C pressed, 0x80149784 repeat). While the suppress counter (u8 0x80111960) is nonzero it counts
 * down and zeroes all game-side pad words and sticks. Otherwise, per port: scales the raw stick bytes (0x80149B50) by the
 * calibration range (0x80149AF8) into 0x80156958, copies the held word (0x80149B30) to 0x80156978 and the press latch
 * (0x80149B10) to 0x80156998 and clears the latch, then for each button bit but START sets a repeat pulse (0x80143A00) when the
 * bit is first held or has been held for 0.2 s (0x80123F94) since its last pulse. Ports enabled by 0x80149B64 are ORed into
 * the ANY words.
 *
 * ROM: 0x800C95DC (928 bytes)
 *
 * Native: the per-pad words are the arrays of the model (pad_calib, stickb, prev, latch, repeat, p1_cur_words, pad_axes, pad_repeat_ts, or_enable); the mutex is
 * the queue word of unk_80149790. A pad index is bounded by the four pads of the loop.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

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
    u32 lock = nat_map_n64(&unk_80149790.unk_18);

    rom_osRecvMesg(lock, 0, 1);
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
            unk_80156998[i] = 0;
        }
        rom_osSendMesg(lock, 0, 0);
        return;
    }
    repeat_time = repeat_sec;
    for (i = 0; i < 4; i++) {
        x = pp_pad_stick_scale(1.0f, (f32)pad_calib[i].x, stickb[i].raw_x_0);
        pad_axes[i].v = pp_pad_stick_scale(1.0f, (f32)pad_calib[i].y, stickb[i].raw_y);
        pad_axes[i].h = x;
        p1_cur_words[i] = prev[i].buttons;
        held = (s32)p1_cur_words[i];
        unk_80156998[i] = latch[i].buttons;
        latch[i].buttons = 0;
        repeat[i].buttons = 0;
        if (held != 0)
            last_input = sched.retrace_count;
        connected = or_enable[i].enabled;
        if (connected) {
            any_edge |= unk_80156998[i];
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
    rom_osSendMesg(lock, 0, 0);
}

PPRet pp_thunk_controller_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_poll();
    return r;
}
const PPPortInfo pp_info_controller_poll = { "controller_poll", 0x800C95DCu, "", 'v', 32, pp_thunk_controller_poll, 'g' };

static f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw)
{
    f32 v = ((f32)raw * range) / calib;

    if (v < -range)
        v = -range;
    else if (range < v)
        v = range;
    return v;
}
