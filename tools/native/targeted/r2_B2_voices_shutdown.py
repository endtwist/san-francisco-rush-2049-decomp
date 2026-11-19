"""Seeds for voices_shutdown (0x800A4B6C), which no session calls. Entry only (made up from the C, no ROM data); the reference records the result
(seed_cases.py) and the declared callee log is checked."""
import struct

TEMPLATE = {'addr': 0x800A4B6C, 'sym': b'voices_shutdown', 'ret': 'v'}
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80152770
STACK = 0x80819FF0


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]
STOP_ALL, HEAP_FREE = 0x800958B8, 0x80095FD8
RUNNING = 0x80110284        # snd_manager.voices_running (byte, the high byte of the word)
STOP_PENDING = 0x8011028C   # the byte the audio thread clears
TABLE, POOL = 0x80144C48, 0x80146100
LIST_HEAD = 0x80146168      # voice_req_active_list.head (the list header at 0x80146160 + 8)


def seeds(D):
    out = []
    for table in (0, 0x80300000, 0x80344440):
        for pool in (0, 0x80380000, 0x80388880):
            for running in (0, 1):
                w = {RUNNING: running << 24, STOP_PENDING: 0, LIST_HEAD: 0, TABLE: table, POOL: pool}
                kids = [D.kid(STOP_ALL)]
                for blk in (table, pool):
                    kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(HEAP_FREE, [blk, 0]), D.kid(SEND, [LOCK, 0, 0])]
                out.append({'args': [], 'words': w, 'kids': kids})
    return out
