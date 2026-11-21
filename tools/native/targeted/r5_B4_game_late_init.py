"""Seeds for game_late_init (0x800EEA7C). The sessions never record it: it runs once at boot, on the main thread, before the
recorder starts, and the other host threads run during it. The seeds state the entry (the boot info word 0x80000300, the screen size
words, the three heap blocks the allocator hands back and their alignment, the stale values of the words the function overwrites,
the held sound blocks, the byte at 0x80156994 that skips the two frees, the font mutex byte at 0x801147C0 on both sides) and the callee
log in call order; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800EEA7C, 'sym': b'game_late_init', 'ret': 'v', 'sp': 0x8081A000}

HEAP_SYSTEM_INIT, PROFILE_SLOTS_INIT, VI_MODE_INDEX, VIEWPORT_SETUP = 0x800E7D0C, 0x800CDEEC, 0x80001DFC, 0x80001B44
HEAP_ALLOC, HEAP_ALLOC_TOP, USE_COUNT_ADJUST, HEAP_FREE = 0x80097470, 0x800CC3C0, 0x800962D4, 0x80095FD8
SCENE_RESET, HUD_POOL_INIT, VIEW_RECORDS_RESET, VOICE_START = 0x800A5B3C, 0x800A5488, 0x800B82C8, 0x800C8B8C
RECV, SEND, CREATE = 0x80007270, 0x800075E0, 0x80006A00
INPUT_RESET, PLAYER_STATE_SET, OPTIONS_DEFAULTS, VI_TICK = 0x800EE820, 0x800C9158, 0x800DE45C, 0x80001350
SND_LOCK, FONT_Q, FONT_Q_SLOTS = 0x80152770, 0x801461D0, 0x801461FC
SND_BUFFERS = 0x8011025C
SIZE = 140832


def aligned(x):
    return (x + 32) & ~63 & 0xFFFFFFFF


def seed(D, boot=1, width=320, height=240, a=0x80200010, b=0x80F00020, c=0x80E00030, held=(0, 0), flag=0, font_mutex=0, stale=1,
         mode=1):
    s = 0x5A5A0000 if stale else 0
    words = {0x80000300: boot, 0x8002AFC0: width, 0x8002AFC4: height,
             0x8015F738: s + 1, 0x80161380: s + 2, 0x80161398: s + 3, 0x801613A4: s + 4, 0x80154188: 0x41200000 if stale else 0,
             0x8002EBB0: s + 5, 0x80156CEC: s + 6, 0x80157240: s + 7,
             0x80156C38: s + 8, 0x80156CDC: s + 9, 0x80156C5C: s + 10, 0x80156C3C: 0x12345678 if stale else 0,
             0x80156CBC: 0x9ABCDEF0 if stale else 0, 0x80156BE0: s + 11, 0x80156C58: s + 12,
             0x8015B250: s + 13, 0x8015B260: s + 14, 0x801497C8: s + 15, 0x801497F4: s + 16,
             SND_BUFFERS: held[0], SND_BUFFERS + 4: held[1], 0x80156994: flag << 24, 0x801147C0: font_mutex << 24,
             0x80149DA0: 0x03000000 if stale else 0}
    kids = [D.kid(HEAP_SYSTEM_INIT, [50, 10]), D.kid(PROFILE_SLOTS_INIT),
            D.kid(VI_MODE_INDEX, [], mode), D.kid(VIEWPORT_SETUP, [boot, mode, width, height]),
            D.kid(HEAP_ALLOC, [0, SIZE], a), D.kid(USE_COUNT_ADJUST, [a, 0]),
            D.kid(HEAP_ALLOC_TOP, [0, SIZE], b), D.kid(USE_COUNT_ADJUST, [b, 0]),
            D.kid(HEAP_ALLOC_TOP, [0, SIZE], c), D.kid(USE_COUNT_ADJUST, [c, 0]),
            D.kid(SCENE_RESET), D.kid(HUD_POOL_INIT), D.kid(VIEW_RECORDS_RESET),
            D.kid(VOICE_START, [32, 16, 16, 5, 64, ('f', 0x3F800000), ('f', 0x43480000), 0])]
    if not flag:
        for h in held:
            if h:
                kids += [D.kid(RECV, [SND_LOCK, 0, 1], 0), D.kid(HEAP_FREE, [h, 0]), D.kid(SEND, [SND_LOCK, 0, 0], 0)]
    kids += [D.kid(INPUT_RESET), D.kid(PLAYER_STATE_SET, [0xFFFFFFFF, 0]), D.kid(OPTIONS_DEFAULTS), D.kid(VI_TICK)]
    if not font_mutex:
        kids += [D.kid(CREATE, [FONT_Q, FONT_Q_SLOTS, 1]), D.kid(SEND, [FONT_Q, 0, 0], 0)]
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    out = []
    # the two held sound blocks freed (flag clear), either, neither; the flag set (frees skipped); the font mutex made and not made
    for held in ((0, 0), (0x80300040, 0x80310080), (0x80300040, 0), (0, 0x80310080)):
        for flag in (0, 1):
            for fm in (0, 1):
                out.append(seed(D, held=held, flag=flag, font_mutex=fm))
    # the three blocks at every alignment of a 32-byte granule, the +32 and & ~63 carrying into the next 64
    for a, b, c in ((0x80200000, 0x80F00000, 0x80E00000), (0x8020001F, 0x80F0001F, 0x80E0001F), (0x80200020, 0x80F00020, 0x80E00020),
                    (0x8020003F, 0x80F0003F, 0x80E0003F), (0x80200040, 0x80F00040, 0x80E00040), (0x80200030, 0x80F00010, 0x80E00027),
                    (0x802FFFE0, 0x80FFFFE0, 0x80EFFFE0), (0x8020FFFF, 0x80F1FFFF, 0x80E2FFFF)):
        out.append(seed(D, a=a, b=b, c=c))
    # boot info word values, screen sizes, mode index, a clear stale state
    for boot, w, h, mode in ((0, 0, 0, 0), (2, 640, 480, 2), (0x80000001, 320, 240, 0), (3, 384, 288, 1), (1, 0x7FFFFFFF, -1, 5)):
        if boot:
            out.append(seed(D, boot=boot, width=w, height=h, mode=mode, stale=0))
    out.append(seed(D, stale=0, held=(0x803FFFE0, 0x80400000), flag=0, font_mutex=1))
    return out
