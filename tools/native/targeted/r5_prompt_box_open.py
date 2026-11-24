"""Seeds for prompt_box_open (0x800DDFAC), which no recorded session calls: every player 0 .. 3 with the state of the player's two boxes (modes 0 / 0, 0 / x, x / 0, x / y;
both taken runs the index to 2 and writes into the next player's first box: not seeded for player 3, where it leaves the table), the table already initialised (the byte at
0x80116DB8 set) and not (lower bytes only set: still not), every mode in {0, 1, 2, 3, 10, 11, -1} (the byte at 0x80116DB4 is set only by 10; modes 1 and 2 set every player,
the others the opened player), the four pads' answers of in_any_enable_get / in_stick_dpad_get (bytes 0, 1, 0x7F, 0x80, 0xFF, with high bits), the tick counter and the tick rate
(60, 59.94, 50, 0, 0.1, negative, 1e9: the deadline 3 * rate as an integer plus the tick, wrapping), the player's rumble pak byte (0, 1, 0xFF), the four 16-bit arguments
(0, 1, -1, 0x7FFF, 0x8000, 0x12345, 0x7FFFFFFF, 0x80000000: halfword truncation). The callees in_any_enable_get / in_stick_dpad_get / player_state_set / player_mode_set are `dc-direct` (dc_headers.tsv): both sides run them, so the pad answers are the
bytes at or_enable / stick_dpad. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800DDFAC, 'sym': b'game/render/prompt_box_open.c', 'ret': 'v', 'sp': 0x8081A000}

BOXES = 0x80153FD8
FLAG_B4, FLAG_B8 = 0x80116DB4, 0x80116DB8
TPS, TICK = 0x8002AFB4, 0x8002EB64
PAKS = 0x80144030
ANY, STICK, STATE_SET, MODE_SET = 0x800DDF28, 0x800DDEA4, 0xC9158 | 0x80000000, 0x800C84C0
STATE_SET = 0x800C9158
ENABLE_W, STICK_W = 0x80149B64, 0x80149B74      # or_enable[0..3].enabled and stick_dpad[0..3].enabled: the bytes in_any_enable_get / in_stick_dpad_get return (dc-direct callees: both sides run them)


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    pad_vals = (0, 1, 0x7F, 0x80, 0xFF, 0x1234, 0xFFFFFFFF, 0x80000000, 0x00000100, 0xFFFFFF7F)
    tps_vals = (60.0, 59.94, 50.0, 0.0, 0.1, -60.0, 1e9, 3.5)
    tick_vals = (0, 100, 0x7FFFFFFF, 0xFFFFFFF0, 12345, 0x80000000)
    argv = (0, 1, -1, 0x7FFF, 0x8000, 0x12345, 0x7FFFFFFF, 0x80000000, 0xFFFF)
    slot_states = ((0, 0), (0, 3), (5, 0), (2, 7))
    n = 0
    for player in range(4):
        for ss in slot_states:
            for init in (0x01000000, 0x00000000, 0x00FFFFFF, 0x80000000):
                for mode in (0, 1, 2, 3, 10, 11, -1):
                    initialised = (init >> 24) != 0
                    if player == 3 and initialised and ss[0] != 0 and ss[1] != 0:
                        continue            # both boxes taken: the index runs to 2, past the table
                    if init in (0x00FFFFFF, 0x80000000) and mode not in (0, 10, 2):
                        continue
                    n += 1
                    pads = [pad_vals[(n + k * 3) % len(pad_vals)] & 0xFF for k in range(8)]
                    flag_b4 = (0, 0x01000000, 0x7F000000)[n % 3]
                    words = {ENABLE_W: pads[0] << 24 | pads[2] << 16 | pads[4] << 8 | pads[6], STICK_W: pads[1] << 24 | pads[3] << 16 | pads[5] << 8 | pads[7],
                             FLAG_B4: flag_b4, FLAG_B8: init, TPS: fbits(tps_vals[n % len(tps_vals)]), TICK: tick_vals[(n // 2) % len(tick_vals)],
                             PAKS + 0x304 * player + 4: (0x00, 0x00000100, 0x01010101, 0xFF00FF00, 0x00FF0000)[n % 5]}
                    for s in range(2):
                        b = BOXES + 88 * player + 44 * s
                        words[b] = (0x00000000, 0x01010100, 0x01000000, 0x00FF0000)[(n + s) % 4]
                        words[b + 20] = ss[s]
                        words[b + 4] = 0x11223344
                        words[b + 8] = 0x55667788
                        words[b + 12] = 0x99AABBCC
                        words[b + 16] = 0x7F000000
                        words[b + 24] = 0xAAAA5555
                        words[b + 28] = 0x1234ABCD
                    for q in range(8):
                        b = BOXES + 44 * q
                        if q // 2 != player:
                            words.setdefault(b + 20, (0, 4, 9, 0)[(q + n) % 4])
                            words.setdefault(b, 0x01000000 if q % 2 else 0)
                    args = [player, mode] + [argv[(n + 2 * k) % len(argv)] for k in range(4)]
                    out.append({'args': args, 'words': words})
    return out
