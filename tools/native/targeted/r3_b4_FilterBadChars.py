"""Seeds for FilterBadChars (0x800F084C): the sessions pass one name (no match) over a 21-word list. Targeted: the list ends at the first empty entry (k entries, k = 1, 5, 21) or has no end within its 22 entries (k = 22: the original read the words behind its copy of the table, which
the image holds as zero, so it stopped there too), and names that contain a listed word, so that checkword matches and overwrites the letters.
The name is a string in the caller's frame (checkword writes it; the model has no home for the sessions' buffer at 0x803BAC98). checkword is a
direct callee: the reference runs it for real."""
import r3_b4_lib as L
import r2_b4_lib as R

TEMPLATE = {'addr': 0x800F084C, 'sym': b'FilterBadChars', 'ret': 'i'}
TABLE = 0x801149B4
TEXT = 0x80120678
WORDS = ['BADWRD', 'NASTY', 'ROTTEN', 'SPOILT', 'WORSE', 'AWFUL', 'DREAD', 'GRIM', 'HORRID', 'LOUSY', 'VILE', 'CRUDE', 'CHEAP', 'SHODDY',
         'POOR', 'DIRE', 'BLEAK', 'DRAB', 'GLOOM', 'MEAN', 'SOUR', 'STALE']


def seeds(D):
    R.use_sp(0x800F084C)
    name_addr = R.SP + 0x40
    out = []
    names = ['HELLO', 'XXBADWRDYY', 'A NASTY ONE', 'ROTTEN9STALE', 'WORSE', 'B A D W R D', 'GLOOMSOURMEAN', 'SHODDYSHODDY', 'ZZZZ', 'STALE']
    for k in (1, 5, 21, 22):
        for ni, nm in enumerate(names):
            if k in (1, 5) and ni % 2:
                continue
            w = {}
            for i in range(22):
                s = WORDS[i] if i != k else ''
                for j, ch in enumerate(s):
                    L.put8(w, TEXT + 7 * i + j, ord(ch))
                L.put8(w, TEXT + 7 * i + len(s), 0)
                w[TABLE + 4 * i] = TEXT + 7 * i
            if k == 22:
                w[R.SP] = TEXT + 7 * 22 + 1                   # the word behind the copy of the table (the frame's top): a pointer to a zero byte
            for j, ch in enumerate(nm):
                L.put8(w, name_addr + j, ord(ch))
            out.append({'args': [name_addr], 'words': w, 'kids': []})
    return out
