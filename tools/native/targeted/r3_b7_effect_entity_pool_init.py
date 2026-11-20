"""Seeds for effect_entity_pool_init (0x800B9194): the sessions run it on a few track indices only, so the test `track_index >= 6` (at 5, 6 and 7, with the
debug byte clear) and the language byte's effect on the texture lookups are targeted. Entry only (seed_cases.py, run with r2_b4_seed.py): the
track index, the byte at 0x80156994, the language byte and the six name words; the callee log is the pool_linked_list_init call and, when the
test holds, the six MBOX_FindTexture_Err calls. The reference records the result."""
TEMPLATE = {'addr': 0x800B9194, 'sym': b'effect_entity_pool_init', 'ret': 'v'}
POOL_INIT, FIND = 0x800B04D0, 0x800B24EC
POOL, TRACK, DEBUG, LANG, NAMES, OUT = 0x8013F1E0, 0x8014978C, 0x80156994, 0x80140BDC, 0x80117480, 0x8013F380


def seeds(D):
    out = []
    for track in (0, 1, 5, 6, 7, 12, -1):
        for dbg in (0, 1, 0x80):
            for lang in (0, 1, 2, 5):
                words = {TRACK: (track & 0xFF) << 24, DEBUG: dbg << 24, LANG: lang << 24}
                for i in range(6):
                    words[NAMES + 4 * i] = 0x80120000 + 0x40 * i
                kids = [D.kid(POOL_INIT, [POOL], 0, [(POOL + 16, 0), (POOL + 20, 0x8013C378)])]
                if dbg or track >= 6:
                    for i in range(6):
                        kids.append(D.kid(FIND, [0x80120000 + 0x40 * i, OUT + 2 * i, 0, ((lang - 1) & 0xFF) | (0xFFFFFF00 if (lang - 1) & 0x80 else 0), 1], 0))
                out.append({'args': [], 'words': words, 'kids': kids})
    return out
