"""Seeds for osSetEventMesg (0x80006E10): every event 0..15 of the table at 0x80036710 (old entries random), the queue the platform queues of the boot code
(0x8002ECF8, 0x8002E928, 0x80037AB0), a frame address and 0, messages 0, 1, 0x29B, 0x80000000, 0xFFFFFFFF; event 14 over its three paths: not shutting
down, shutting down with the flag clear (osSendMesg(queue, message, 0) is called, return 0 or -1), shutting down with the flag set; the flag
gEventTypeFlag (0x8002C350) 0, 1 and above 1, __osShutdown (0x8002C36C) 0, 1 and above 1; flag and shutdown set for the other events (no send, flag
untouched). The disable / restore pair is declared (the saved mask is returned and handed back). An event above 15 is outside the table (the
original writes past it). Entry only; the reference records the result (seed_cases.py)."""
import random

TEMPLATE = {'addr': 0x80006E10, 'sym': b'osSetEventMesg', 'ret': 'v', 'sp': 0x8081A000}
DISABLE, RESTORE, SEND = 0x8000C4B0, 0x8000C520, 0x800075E0
TAB, FLAG, SHUT = 0x80036710, 0x8002C350, 0x8002C36C


def seeds(D):
    rnd = random.Random(0x6E10)
    out = []
    queues = [0x8002ECF8, 0x8002E928, 0x80037AB0, 0x8081A0C0, 0]
    msgs = [0, 1, 0x29B, 0x80000000, 0xFFFFFFFF]
    saves = [0, 1, 0x3F01, 0xFFFFFFFF]
    n = 0
    for ev in range(16):
        for flag in (0, 1, 2):
            for shut in (0, 1, 3):
                q = queues[n % len(queues)]
                msg = msgs[(n // 2) % len(msgs)]
                save = saves[n % len(saves)]
                n += 1
                words = {FLAG: flag, SHUT: shut}
                for i in range(16):
                    words[TAB + 8 * i] = rnd.getrandbits(32) & ~3
                    words[TAB + 8 * i + 4] = rnd.getrandbits(32)
                kids = [D.kid(DISABLE, [], save)]
                if ev == 14 and shut and not flag:
                    kids.append(D.kid(SEND, [q, msg, 0], rnd.choice((0, 0xFFFFFFFF))))
                kids.append(D.kid(RESTORE, [save], 0))
                out.append({'args': [ev, q, msg], 'words': words, 'kids': kids})
    for q in queues:
        for msg in msgs:
            for ev in (14, 4, 9, 0, 15):
                words = {FLAG: 0, SHUT: 1, TAB + 8 * ev: 0x8002ECF8, TAB + 8 * ev + 4: 7}
                kids = [D.kid(DISABLE, [], 5)]
                if ev == 14:
                    kids.append(D.kid(SEND, [q, msg, 0], 0))
                kids.append(D.kid(RESTORE, [5], 0))
                out.append({'args': [ev, q, msg], 'words': words, 'kids': kids})
    return out
