"""Seeds for hw_ai_init (0x80010C68): no session calls it (the audio start-up of the sessions does not record it). The argument is the address
of the caller's frequency word (a shadow-stack address); the word holds the requested rate (22050, 32000, 44100, 48000, 0, 1, a value with the
top bit set), osAiSetFrequency answers with the rate it obtained (equal, lower, zero, negative), the allocation hook's call (resource_alloc_init
1024, 128) answers with a block address (low, high, zero, one that wraps past 2^32 when 1024 is added), the byte at 0x80038220 (the event
message word, set to 1 by the call) and the words the call stores (the rate 0x8003828C, the stack block 0x800381F0) start from several values.
The declared callee log is the original's order: queue, event registration, rate, allocation, thread creation, thread start. Entry only; the
reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x80010C68, 'sym': b'hw_ai_init', 'ret': 'v', 'sp': 0x8081A000}
CREATE_Q, SET_EVENT, AI_FREQ, ALLOC, CREATE_T, START_T = 0x80006A00, 0x80006E10, 0x8000BF00, 0x8010FC80, 0x80006F30, 0x80007080
QUEUE, QBUF, MSG, THREAD, ENTRY = 0x800381F8, 0x80038210, 0x80038220, 0x80038040, 0x80010A40
RATE, STACKP = 0x8003828C, 0x800381F0
FREQ_ADDR = 0x8081A100


def seed(freq, got, block, flag=0, rate_before=0, stack_before=0, msgword_low=0, freq_addr=FREQ_ADDR):
    words = {0x80038018: ALLOC, freq_addr: freq, MSG: (flag << 24) | msgword_low, RATE: rate_before, STACKP: stack_before}
    kids = [
        D.kid(CREATE_Q, [QUEUE, QBUF, 4]),
        D.kid(SET_EVENT, [6, QUEUE, MSG]),
        D.kid(AI_FREQ, [freq], got),
        D.kid(ALLOC, [1024, 128], block),
        D.kid(CREATE_T, [THREAD, 0, ENTRY, 0, block + 1024, 122]),
        D.kid(START_T, [THREAD]),
    ]
    return {'args': [freq_addr], 'words': words, 'kids': kids}


def seeds(d):
    global D
    D = d
    out = []
    for freq, got in ((22050, 22050), (32000, 31998), (44100, 44100), (48000, 47994), (0, 0), (1, 0), (0x80000000, 0x7FFFFFFF), (0xFFFFFFFF, 0xFFFFFFFF),
                      (32006, 0xFFFFFFFF), (22050, 5)):
        out.append(seed(freq, got, 0x80300000))
    for block in (0, 1, 0x80000000, 0xFFFFFC00, 0xFFFFFFFF, 0x8031F000, 0x7FFFFFFF):
        out.append(seed(32000, 32000, block))
    for flag in (0, 1, 7, 0xFF):
        out.append(seed(32000, 32000, 0x80301000, flag=flag, msgword_low=0x00ABCDEF))
    for rb, sb in ((0, 0), (0xFFFFFFFF, 0xFFFFFFFF), (32000, 0x80301000), (1, 2)):
        out.append(seed(44100, 44100, 0x80302000, rate_before=rb, stack_before=sb))
    out.append(seed(32000, 32000, 0x80300000, freq_addr=0x8081A2F0))
    out.append(seed(48000, 48000, 0x80300000, freq_addr=0x8081F000))
    return out
