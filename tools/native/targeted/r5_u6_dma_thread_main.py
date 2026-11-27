"""Seeds for dma_thread_main (0x8008AC74): a thread main that never returns, so no session records a call (the DMA thread is created once and
blocks). The case is the thread's work for a message sequence: the queue creation, the list-active byte cleared, then for each message one
osRecvMesg, dma_list_next and, when it answers 0 (the list is done), the completion message to the queue whose address is in the word at
0x80153F1C. The case ends at the next blocking osRecvMesg the declared log has no answer for (the thread parks there: harness `--park`,
DC_PARK=1 for the reference run; `dc-park:` in the header of the converted file). The argument is ignored (0, a pointer, all ones). The prior
state is the active byte 0 / 1 / 0xFF with other bytes of its word set, and the completion queue address (a queue, zero, all ones).
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8008AC74, 'sym': b'dma_thread_main', 'ret': 'v', 'sp': 0x8081A000}
CREATE_Q, RECV, SEND, LIST_NEXT = 0x80006A00, 0x80007270, 0x800075E0, 0x8008ABE4
QUEUE, QBUF, ACTIVE, DONEQ = 0x80153E68, 0x80153EF0, 0x80153F10, 0x80153F1C


def seed(arg, results, active=0, doneq=0x800382B0, low=0, sends=None):
    words = {ACTIVE: (active << 24) | low, DONEQ: doneq}
    words.update(D.queue_created(QUEUE, QBUF, 1))
    kids = [D.kid(CREATE_Q, [QUEUE, QBUF, 1])]
    for i, r in enumerate(results):
        kids.append(D.kid(RECV, [QUEUE, 0, 1], i & 1))
        kids.append(D.kid(LIST_NEXT, [], r))
        if r == 0:
            kids.append(D.kid(SEND, [doneq, 0, 1], (sends or [0] * 8)[i]))
    return {'args': [arg], 'words': words, 'kids': kids}


def seeds(d):
    global D
    D = d
    out = []
    for results in ([], [0], [1], [5], [0xFFFFFFFF], [0, 0], [1, 0], [0, 1], [1, 1, 0], [2, 0, 3, 0], [0x100, 0, 0x80000000, 0]):
        out.append(seed(0, results))
    for arg in (0x12345678, 0xFFFFFFFF, 0x80153E68):
        out.append(seed(arg, [1, 0]))
    for active, low in ((1, 0), (0xFF, 0x00ABCDEF), (0x80, 0x00123456)):
        out.append(seed(0, [0, 1, 0], active=active, low=low))
    for doneq in (0, 0xFFFFFFFF):
        out.append(seed(0, [0, 0], doneq=doneq))
    out.append(seed(0, [0, 0], sends=[1, 0xFFFFFFFF]))
    return out
