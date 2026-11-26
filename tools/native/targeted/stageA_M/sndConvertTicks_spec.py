"""Seeds for sndConvertTicks (0x8001E940), which no recorded session calls (record_calls.py over the 22 sessions, --words 4000000: no call).
*value = ((*value << 16) / rate * 1000) >> 5, rate = synthGetTicksPerSecond(voice) = synth_tick_rate[voice->set == 255 ? 8 : set].rate.
The seeds give the real callee what it reads: the voice's set byte (VoiceState.set, +0x4B) and the tick rate of that set
(synth_tick_rate at 0x8004FA20, 9 entries of 4 bytes). Sets 0..7 and 255 (the default set, entry 8), the values sndSetTempo /
synthSetBpm store (rates of 24..300 BPM x 96 ticks: 0x0C00..0x7800 in 16.16 ticks per second / 256), and times of 0, 1, 1000, 0xFFFF.
Entry only; the reference records the result (seed_cases.py, real callees)."""
TEMPLATE = {'addr': 0x8001E940, 'sym': b'game/audio/musyx/sndConvertTicks.c', 'ret': 'v', 'sp': 0x8083C200}
VOICE = 0x8004BEB8          # synth_voice_table[0]
SLOT = 0x8083C238           # the caller's u32 on its stack frame
TICKS = 0x8004FA20          # synth_tick_rate[9].rate


def put_byte(w, addr, v):
    a = addr & ~3
    sh = (3 - (addr & 3)) * 8
    w[a] = (w.get(a, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seeds(D):
    out = []
    for set_, rate in ((0, 0x1800), (3, 0x0C00), (7, 0x7800), (255, 0x1800), (255, 0x3000), (1, 0x2400)):
        for value in (0, 1, 1000, 0xFFFF):
            w = {SLOT: value}
            put_byte(w, VOICE + 0x4B, set_)
            for k in range(9):
                w[TICKS + 4 * k] = 0x1800
            w[TICKS + 4 * (8 if set_ == 255 else set_)] = rate
            out.append({'args': [SLOT, VOICE], 'words': w})
    return out
