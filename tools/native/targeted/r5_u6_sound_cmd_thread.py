"""Seeds for sound_cmd_thread (0x800992AC): a thread main that never returns, so no session records a call. A case is the thread's work for a
sequence of received messages: the queue creation (0x801427A8, 128 slots), the scheduler registration, then per message one osRecvMesg that stores
the message pointer into the thread's frame word and the body of the loop for it (musyx_sound_cmd_handle: a retrace message runs sound_frame_update,
a command block takes the command lock, runs its opcode and clears its busy byte). The message cases are the entry states and declared callee logs of
r3_B2_sound_cmd.py (every opcode, the sound lists, the node states, the voice requests); here each one is wrapped into the thread's receive, alone
and in pairs whose words do not overlap. The case ends at the next blocking osRecvMesg the log has no answer for (harness `--park`, DC_PARK=1 for
the reference run). Entry only; the reference records the result (seed_cases.py); a wrapped case whose log differs from what the reference calls is
dropped (the tool says how many were kept)."""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r3_B2_sound_cmd as B  # noqa: E402

TEMPLATE = {'addr': 0x800992AC, 'sym': b'sound_cmd_thread', 'ret': 'v', 'sp': 0x8081A000}
CREATE_Q, RECV, SCADD = 0x80006A00, 0x80007270, 0x800005D4
CMDQ, CMDBUF, SCHED = 0x801427A8, 0x80142B70, 0x8002E8E8
CLIENT, MSGWORD = 0x80819FF8, 0x80819FF4        # the frame of the original (0xD0 bytes below the entry sp): client record +0xC8, received message +0xC4


def thread_seed(D, items):
    words = {}
    kids = [D.kid(CREATE_Q, [CMDQ, CMDBUF, 0x80]), D.kid(SCADD, [SCHED, CLIENT, CMDQ])]
    for sd in items:
        msg = sd['args'][0]
        kids.append(D.kid(RECV, [CMDQ, MSGWORD, 1], 0, [(MSGWORD, msg)]))
        kids += sd['kids']
        words.update(sd['words'])
    return {'args': [0], 'words': words, 'kids': kids}


def seeds(D):
    single = B.seeds(D)
    out = [thread_seed(D, [])]
    out += [thread_seed(D, [s]) for s in single]
    rng = random.Random(0x5EED)
    n = 0
    for _ in range(4000):
        a, b = rng.sample(single, 2)
        if a['args'][0] == b['args'][0] or set(a['words']) & set(b['words']):
            continue
        out.append(thread_seed(D, [a, b]))
        n += 1
        if n >= 120:
            break
    return out
