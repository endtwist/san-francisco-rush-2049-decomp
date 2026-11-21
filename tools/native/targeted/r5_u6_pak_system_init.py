"""Seeds for pak_system_init (0x800A4508): no session calls it (the pak system starts once, outside the recorded sessions). The argument is the
error callback stored at 0x80144008 (0, 1, the pak error box 0x800DE20C, all ones, a bit pattern). The words the call sets start from zero
or from junk (the free list header 0x801460E0 with a count, head and tail, the four note list headers at 0x80144D60, the byte +5 of the
four 772-byte port records at 0x80144030 with the bytes around it set, the note handles at 0x80144C60, the active flag 0x8011EAE0).
The declared callee log is the original's order: 64 list_insert_before calls (the free list, the handle of note k, the head: the callee's
effect on the header and on the note's link words is declared by the model below), then per port pak_state_reset, then the thread
creation (thread 2, entry 0x8008A77C, priority 6) and start, then pak_insert_poll. Entry only; the reference records the result
(seed_cases.py)."""
TEMPLATE = {'addr': 0x800A4508, 'sym': b'pak_system_init', 'ret': 'v', 'sp': 0x8081A000}
LIST_INSERT, STATE_RESET, INSERT_POLL, CREATE_T, START_T = 0x80091FBC, 0x800A3724, 0x800A43FC, 0x80006F30, 0x80007080
CB, FREE, HANDLES, NOTES, NLISTS, PAKS, ACTIVE = 0x80144008, 0x801460E0, 0x80144C60, 0x80144DC0, 0x80144D60, 0x80144030, 0x8011EAE0
THREAD, STACK, ENTRY = 0x800349F0, 0x800329F0, 0x8008A77C


def seed(mode, junk=0, active=0):
    words = {CB: junk and 0xDEADBEEF, ACTIVE: active << 24 | (0x00123456 if junk else 0)}
    for k in range(8):
        words[FREE + 4 * (k % 4)] = 0
    if junk:
        words.update({FREE: 0x01010000 | junk, FREE + 4: 7 + junk, FREE + 8: 0x80144C60, FREE + 12: 0x80144C80})
        for p in range(4):
            words[NLISTS + 16 * p] = 0x00010000 | (junk << 8)
            words[NLISTS + 16 * p + 4] = 3 + p
            words[NLISTS + 16 * p + 8] = 0x80144C60 + 4 * p
            words[NLISTS + 16 * p + 12] = 0x80144C70 + 4 * p
        for k in (0, 5, 63):
            words[HANDLES + 4 * k] = 0x12345678 + k
    for p in range(4):
        # bytes +4 .. +7 of the port record: the byte +5 is cleared by the call, +4 / +6 / +7 stay
        words[PAKS + 772 * p + 4] = (0x11 + p) << 24 | ((junk and 0x80 + p) << 16) | (0x22 + p) << 8 | (0x33 + p)
    kids = []
    head, count, tail = 0, 0, 0
    link = {}
    for k in range(64):
        obj, note = HANDLES + 4 * k, NOTES + 76 * k
        chg = []
        before = head
        if before == 0:      # the first insertion: appended at the tail of an empty list
            chg += [(note + 4, tail), (FREE + 12, obj), (FREE + 8, obj), (note, 0)]
            head = tail = obj
        else:                # before the head of a doubly linked list: the head has no predecessor
            at = NOTES + 76 * ((before - HANDLES) // 4)
            chg += [(FREE + 8, obj), (note + 4, 0), (at + 4, obj), (note, before)]
            head = obj
        count += 1
        chg.append((FREE + 4, count))
        kids.append(D.kid(LIST_INSERT, [FREE, obj, before], 0, chg))
    for p in range(4):
        kids.append(D.kid(STATE_RESET, [p], 0))
    kids += [D.kid(CREATE_T, [THREAD, 2, ENTRY, 0, STACK, 6]), D.kid(START_T, [THREAD]), D.kid(INSERT_POLL, [])]
    return {'args': [mode], 'words': words, 'kids': kids}


def seeds(d):
    global D
    D = d
    out = [seed(m) for m in (0, 1, 0x800DE20C, 0xFFFFFFFF, 0x12345678)]
    out += [seed(m, junk=j, active=a) for m, j, a in ((0x800DE20C, 1, 1), (0, 2, 0), (0xFFFFFFFF, 3, 1), (5, 9, 0xFF))]
    return out
