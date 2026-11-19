"""Seeds for pak_note_image_release (0x800C7308), which no recorded session calls: the argument is the address of a word that holds an object;
the object's word at +44 (an image is attached) and pointer at +8 (the image). Flag zero / non-zero / negative, image pointer null / set.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800C7308, 'sym': b'', 'ret': 'v'}

HANDLE = 0x80300100
OBJ = 0x80300200
IMAGE = 0x80300800
FREE_IMG = 0x800A25C0


def seeds(D):
    out = []
    for flag in (0, 1, 0xFFFFFFFF, 0x100):
        for image in (0, IMAGE):
            kids = []
            if flag != 0 and image != 0:
                kids.append(D.kid(FREE_IMG, [IMAGE]))
            out.append({'args': [HANDLE], 'words': {HANDLE: OBJ, OBJ + 8: image, OBJ + 44: flag}, 'kids': kids})
    return out
