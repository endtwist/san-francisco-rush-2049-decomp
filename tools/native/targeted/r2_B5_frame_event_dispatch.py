"""Seeds for frame_event_dispatch (0x800EE5DC), which no recorded session calls (it hands a message over a queue to the scheduler thread, so the
recorder drops it): receive one scheduler message and switch on its type: 1 (retrace: start a frame when the framebuffers agree and nothing
is pending), 2750 (submit the frame's task), 2 (a frame finished) and a type the function ignores. Type 4 (reset) never returns and has no
seed. The message record is the s16 at 0x8002EB70 (a mapped halfword), so the type is the seed's word; the pointer the receive writes into
the function's frame is stated as the call's effect. Variations for type 1: the two framebuffer answers equal or not, each of the three
pending flags, tick equal to or different from ticks_02EB98, frame_events_pending 0, 1, 2, 3. The reference records the result
(seed_cases.py)."""
TEMPLATE = {'addr': 0x800EE5DC, 'sym': b'', 'ret': 'v'}

MSG = 0x8002EB70
CELL = 0x80819FF8               # the word of the caller's frame the message pointer goes to (the function's frame, 8 bytes below the stack pointer)
FLAGS = 0x80035470              # bytes: current, pending, render, (unused)
TICK = 0x8002EB64
TICKS = 0x8002EB98
EVENTS = 0x80114730
COUNTER = 0x80151AE0
TOGGLE = 0x801161CC
FRAMEIDX = 0x8015F72C


def base(D, typ):
    return [D.kid(0x80007270, [0x8002ECF8, CELL, 1], 0, [(CELL, MSG)])]


def words(typ, cur=0, pend=0, render=0, tick=1, ticks=2, events=0, counter=5, toggle=0, idx=0):
    return {MSG: (typ & 0xFFFF) << 16, FLAGS: (cur << 24) | (pend << 16) | (render << 8), TICK: tick, TICKS: ticks, EVENTS: events,
            COUNTER: counter, TOGGLE: toggle, FRAMEIDX: idx << 16}


def seeds(D):
    out = []
    # type 1: every combination of the conditions
    for same in (0, 1):
        for cur in (0, 1):
            for pend in (0, 1):
                for render in (0, 1):
                    for tick_eq in (0, 1):
                        for events in (0, 1, 2, 3):
                            fb = 0x8030A000
                            kids = base(D, 1) + [D.kid(0x80007790, [], fb), D.kid(0x800077D0, [], fb if same else fb + 0x25800)]
                            go = same and not cur and not pend and not render and not tick_eq and events < 2
                            if go:
                                kids += [D.kid(0x800EDDC0, []), D.kid(0x800075E0, [0x8002ECC0, 0x80142D90, 1], 0)]
                            out.append({'args': [], 'words': words(1, cur, pend, render, tick=7, ticks=7 if tick_eq else 8, events=events,
                                                                    counter=0x7FFFFFFF if events == 2 else 5), 'kids': kids})
    # type 2750: render flag cleared, the task submitted, the frame index toggled, the pending count up
    for render in (0, 1):
        for idx in (0, 1):
            for events in (0, 1, 5):
                out.append({'args': [], 'words': words(2750, render=render, events=events, idx=idx),
                            'kids': base(D, 2750) + [D.kid(0x800EDACC, [])]})
    # type 2: the toggle word flips bit 0, the pending count down
    for toggle in (0, 1, 2, 0x80000001):
        for events in (0, 1, 2):
            out.append({'args': [], 'words': words(2, events=events, toggle=toggle), 'kids': base(D, 2)})
    # types the function does not handle
    for typ in (0, 3, 5, 7, 2749, 2751, 0x7FFF):
        out.append({'args': [], 'words': words(typ), 'kids': base(D, typ)})
    return out
