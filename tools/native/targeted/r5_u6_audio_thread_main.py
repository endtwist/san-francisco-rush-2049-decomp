"""Seeds for audio_thread_main (0x8008AA40): a thread main that never returns, so no session records a call. A case is the thread's work for a
sequence of scheduler messages: the queue creation (0x80152788, 8 slots), the scheduler registration (the client record is a word pair of the
thread's frame), the accumulator cleared, then per message one osRecvMesg that stores the message pointer into the frame word and the switch on
the s16 at the pointer (the scheduler's retrace or pre-NMI message, MSG_OF below): 1 = retrace (the frame callback word 0x8011EAA8, when nonzero, is called with itself as argument after the wait for the
scheduler's current task 0x8002EB5C to differ from cur_aud 0x8002AFA0; then the step 0x8002AFB8 is added to the accumulator 0x80152748, which wraps
at 14400.0), 4 = pre-NMI (snd_pre_nmi). Seeds: both kinds, the callback zero /
set, cur_aud zero / different from the scheduler's current task, steps that reach, equal and pass the wrap (14400.0 exactly does not wrap), and
messages in sequence. A message whose wait would never end (cur_aud nonzero and equal) is not a case. The case ends at the next blocking osRecvMesg
the log has no answer for (harness `--park`, DC_PARK=1 for the reference run). Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x8008AA40, 'sym': b'audio_thread_main', 'ret': 'v', 'sp': 0x8081A000}
CREATE_Q, RECV, SCADD, PRE_NMI = 0x80006A00, 0x80007270, 0x800005D4, 0x800205E4
QUEUE, QBUF, SCHED = 0x80152788, 0x801527A8, 0x8002E8E8
CLIENT, MSGWORD = 0x80819FF0, 0x80819FF8       # the frame of the original: client record +0, received message +8
CB, CUR_AUD, SCHED_CUR, CLOCK, TICK = 0x8011EAA8, 0x8002AFA0, 0x8002EB5C, 0x80152748, 0x8002AFB8
# the messages the scheduler sends a client (boot_sched.c, the only writer of its client queues): &sc->retrace_msg (s16 1, sched +0) and
# &sc->prenmi_msg (s16 4, sched +0x20: the OSScMsg records are 32 bytes), set once by osCreateScheduler (boot_sched.c:133-134); no other kind reaches the queue
MSG_OF = {1: SCHED, 4: SCHED + 0x20}
# the frame callback word holds 0 or snd_audio_frame, the only callback the game installs (hw_frame_callback_install ->
# audio_frame_callback_set; hw_frame_callback_remove clears it)
SND_FRAME = 0x80013DEC


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seed(kinds, cb=0, cur=0, sched=0x80140000, tick=1.0, clock0=1.5):
    words = {CB: cb, CUR_AUD: cur, SCHED_CUR: sched, TICK: fb(tick), CLOCK: fb(clock0), SCHED: 1 << 16, SCHED + 0x20: 4 << 16}
    words.update(D.queue_created(QUEUE, QBUF, 8))
    kids = [D.kid(CREATE_Q, [QUEUE, QBUF, 8]), D.kid(SCADD, [SCHED, CLIENT, QUEUE])]
    for i, k in enumerate(kinds):
        m = MSG_OF[k]
        kids.append(D.kid(RECV, [QUEUE, MSGWORD, 1], 0, [(MSGWORD, m)]))
        if (k & 0xFFFF) == 1 and cb:
            kids.append(D.kid(cb, [cb], 0))
        elif (k & 0xFFFF) == 4:
            kids.append(D.kid(PRE_NMI, [], 0))
    return {'args': [0], 'words': words, 'kids': kids}


def seeds(d):
    global D
    D = d
    out = [seed([])]
    for k in (1, 4):
        out.append(seed([k]))
        out.append(seed([k], cb=SND_FRAME, cur=0x80150000, sched=0x80150004))
    out.append(seed([1], cb=SND_FRAME, cur=0, sched=0))              # cur_aud zero: no wait even when the scheduler's task is zero too
    out.append(seed([1], cb=SND_FRAME, cur=0, sched=0x80150000))
    out.append(seed([1], cb=SND_FRAME, cur=0xFFFFFFFF, sched=0x80150000))
    out.append(seed([1, 4, 1, 1, 4], cb=SND_FRAME, cur=0x80150000, sched=0x80150004))
    out.append(seed([4, 4, 4]))
    out.append(seed([1, 1, 1], cb=SND_FRAME))
    # the accumulator: steps below, at and above the wrap
    for tick, clock0, n in ((7200.0, 0.0, 2), (7200.0, 0.0, 3), (14400.0, 0.0, 1), (14400.0, 0.0, 2), (14400.0, 0.5, 1), (0.0, 14400.0, 2), (0.5, 14399.75, 3),
                            (1.0, 14400.0, 1), (20000.0, 0.0, 2), (-1.0, 0.0, 2), (3.0e7, 0.0, 2), (16.5, 14390.0, 4), (0.1, 0.0, 5)):
        out.append(seed([1] * n, tick=tick, clock0=clock0))
        out.append(seed([1] * n, tick=tick, clock0=clock0, cb=SND_FRAME, cur=0x80150000, sched=0x80150004))
    out.append(seed([1], tick=float('nan')))
    out.append(seed([1, 1], tick=float('inf')))
    return out
