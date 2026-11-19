"""Seeds for pak_notes_close_all (0x800A3640): the handles of a port's list (head word 0x80144D60 + 16 * index + 8); a handle's word is the
note object, whose first word is the next handle, +8 the completion callback, +16 the port byte, +72 the image address. For each handle:
callback if set, image freed under the lock (0x80152770) if set, handle moved from its port's list to the free list 0x801460E0 (head word
0x801460E8). Ports 0, 1, 3, lists of 0 / 1 / 2 / 3 handles, callback and image set / clear, free list empty or not.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A3640, 'sym': b'', 'ret': 'v'}

LISTS, FREE_HEAD = 0x80144D60, 0x801460E8
RECV, SEND, HEAP_FREE, LIST_REMOVE, LIST_INSERT = 0x80007270, 0x800075E0, 0x80095FD8, 0x8009211C, 0x80091FBC
LOCK, FREE_LIST = 0x80152770, 0x801460E0
CALLBACK = 0x80094C28


def handle(n):
    return 0x80144C60 + 4 * n      # the note handle pool


def obj(n):
    return 0x80144DC0 + 76 * n     # the note record pool


def seeds(D):
    out = []
    for index in (0, 1, 3):
        for specs in ([], [(1, 1)], [(0, 0)], [(1, 0)], [(0, 1)], [(1, 1), (0, 0)], [(0, 1), (1, 0), (1, 1)], [(1, 1)] * 3):
            for free_head in (0, handle(40)):
                w = {FREE_HEAD: free_head, LISTS + 16 * index + 8: handle(0) if specs else 0}
                kids = []
                for k, (cb, img) in enumerate(specs):
                    w[handle(k)] = obj(k)
                    w[obj(k)] = handle(k + 1) if k + 1 < len(specs) else 0
                    w[obj(k) + 8] = CALLBACK if cb else 0
                    w[obj(k) + 16] = index << 24
                    w[obj(k) + 72] = (0x80400000 + 0x1000 * k) if img else 0
                    if cb:
                        kids.append(D.kid(CALLBACK, [handle(k)]))
                    if img:
                        kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(HEAP_FREE, [0x80400000 + 0x1000 * k, 0]), D.kid(SEND, [LOCK, 0, 0])]
                    kids += [D.kid(LIST_REMOVE, [LISTS + 16 * index, handle(k)]), D.kid(LIST_INSERT, [FREE_LIST, handle(k), free_head])]
                out.append({'args': [index], 'words': w, 'kids': kids})
    return out
