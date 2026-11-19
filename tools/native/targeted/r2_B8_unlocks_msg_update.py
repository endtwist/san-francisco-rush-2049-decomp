"""Seeds for unlocks_msg_update (0x800F2718), which no session calls: the new-unlocks message of the results flow. Entry only (seed_cases.py); the reference
records the result.

Words the call reads: the human count (s16 at 0x8014A108, the high half of its word), the five new-unlock flags (bytes from 0x80142694), the pressed word of each player record
(+4 of the 76-byte record at 0x8014A118), the four sound-handle boxes (0x80149418), the circuit-code flag (byte 0x80143CE8) and the game mode (0x8014A110). The callee log is
what the original makes: per player with the flag set, viDeadlinePassed when no START / A bit is in the pressed word, menu_input_sound_play to consume the press; per player
without the flag a ui_box_release when it holds a box; then results_screen_mode_set when no flag is left (2 with the circuit code, 3 for game modes 0, 2 and 3, else 0)."""

NUM_HUMANS = 0x8014A108
NEW_FLAG = 0x80142694
PLAYERS = 0x8014A118
BOXES = 0x80149418
CIRCUIT = 0x80143CE8
MODE = 0x8014A110

TEMPLATE = {'addr': 0x800F2718, 'sym': b'unlocks_msg_update', 'ret': 'v', 'sp': 0x8081A000}

DEADLINE = 0x800015BC
SOUND = 0x800B5FC4
BOX_RELEASE = 0x800DC720
MODE_SET = 0x800F1210


def seed(D, humans, flags, edges, boxes, circuit, mode, deadline):
    """deadline: the answers of viDeadlinePassed in call order"""
    words = {}
    words[NUM_HUMANS] = (humans & 0xFFFF) << 16
    fb = (flags + [0] * 5)[:5]
    words[NEW_FLAG] = fb[0] << 24 | fb[1] << 16 | fb[2] << 8 | fb[3]
    words[NEW_FLAG + 4] = fb[4] << 24
    for i, e in enumerate(edges):
        words[PLAYERS + 76 * i + 4] = e
    for i, b in enumerate(boxes):
        words[BOXES + 4 * i] = b
    words[CIRCUIT] = circuit << 24
    words[MODE] = mode
    # the callee log, built in call order
    kids = []
    dl = list(deadline)
    flag = list(fb)
    for i in range(humans):
        if flag[i] == 1:
            e = edges[i] if i < len(edges) else 0
            hit = bool(e & 3)
            if not hit:
                r = dl.pop(0) if dl else 0
                kids.append(D.kid(DEADLINE, [e], r))
                hit = bool(r)
            if hit:
                kids.append(D.kid(SOUND, [e]))
                flag[i] = 0
        elif (boxes[i] if i < len(boxes) else 0) != 0:
            kids.append(D.kid(BOX_RELEASE, [boxes[i]]))
    if all(flag[i] != 1 for i in range(humans)):
        if circuit:
            kids.append(D.kid(MODE_SET, [2]))
        elif mode in (0, 3, 2):
            kids.append(D.kid(MODE_SET, [3]))
        else:
            kids.append(D.kid(MODE_SET, [0]))
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    S = lambda *a: seed(D, *a)
    return [
        S(0, [], [], [], 0, 0, []),                                   # no humans: the mode is set at once
        S(1, [0], [0], [0], 0, 0, []),                                # one human, no flag
        S(1, [1], [1], [0], 0, 0, []),                                # START / A bit set: sound, flag cleared, mode 3
        S(1, [1], [2], [0], 0, 0, []),
        S(1, [1], [3], [0], 0, 2, []),                                # game mode 2
        S(1, [1], [4], [0], 0, 0, [1]),                               # no bit: the deadline passed
        S(1, [1], [4], [0], 0, 0, [0]),                               # no bit, deadline not passed: the flag stays, nothing is set
        S(2, [1, 1], [1, 4], [0, 0], 0, 0, [0]),                      # second player still waiting
        S(2, [1, 0], [1, 0], [0, 0x80200000], 0, 0, []),              # second player without the flag holds a box: released
        S(2, [0, 0], [0, 0], [0x80200010, 0x80200020], 1, 0, []),     # both boxes released, circuit code: mode 2
        S(4, [1, 1, 1, 1], [1, 2, 3, 8], [0, 0, 0, 0], 0, 0, [1]),
        S(4, [0, 1, 0, 1], [0, 5, 0, 7], [1, 2, 0, 0], 0, 4, [0]),    # game mode 4: mode 0
        S(3, [0, 0, 0], [0, 0, 0], [0, 0, 0], 0, 1, []),               # game mode 1: mode 0
        S(3, [0, 0, 0], [0, 0, 0], [0, 0, 0], 0, 3, []),               # game mode 3
        S(3, [0, 0, 0], [0, 0, 0], [0, 0, 0], 0, 5, []),               # game mode 5
    ]
