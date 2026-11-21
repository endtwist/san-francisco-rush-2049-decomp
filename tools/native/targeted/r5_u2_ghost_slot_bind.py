"""Seeds for ghost_slot_bind (0x800CBF2C) and, through back_select_seeds, ghost_slot_bind_back_select (0x800CC804): no session calls either. A slot of the
pak entry pool whose entry holds a note handle (+4), the samples handle (+36) and the ghost block handle (+40). The paths: a bound entry with no note
(returns 1, with `back` after ghost_load_inflate), a bound entry with a note (the entry's own release: the samples block and the note's image block are
freed with the heap copies of the original, free or used neighbours), no image, a note whose load leaves no image (returns 0), the two verify calls in
every combination of results (the second only after a non-zero first), `back` (ghost_load_inflate: its effect on the entry and block declared) and
`select` (heap_block_resize, two heap_block_relocate calls that move nothing, the header, the samples or both). Entry only; the reference records the
result (seed_cases.py). The release path uses the heap of r2_B8_ghost_entry_images_release.py: a heap of six blocks inside the display-list buffers so
every word the free touches has a member of the model."""
import r5_u2_ghost_lib as L

TEMPLATE = {'addr': 0x800CBF2C, 'sym': b'ghost_slot_bind', 'ret': 'i', 'sp': 0x8081A000}

A1 = 0x80124FE8
HP = A1 + 0x1000
SLOTS = A1 + 32
MENU = A1 + 0x800
DEFAULT_HEAP = 0x801527C8


def blk(i):
    return A1 + 0x120 * i


def heap(m, used):
    m.put(DEFAULT_HEAP, HP)
    m.put(HP + 4, 0)
    m.put(HP + 8, blk(0))
    m.put(HP + 12, blk(5))
    m.put(HP + 16, blk(6))
    m.put(HP + 24, 16)
    m.put(HP + 28, SLOTS)
    m.put(HP + 32, 0)
    for i in range(6):
        b = blk(i)
        m.put(b + 4, blk(i + 1) if i < 5 else 0)
        m.put(b + 8, blk(i - 1) if i > 0 else 0)
        m.put(b + 12, 0x100)
        m.put(b + 16, SLOTS + 4 * i)
        m.put(SLOTS + 4 * i, b + 32)
        m.put(b + 20, (used[i] & 0xFF) << 24)


def free_kids(D, used, i):
    def poison(a, n):
        return L.kid(D, L.POISON, [a, n], 0, {a + 4 * k: 0x7FFF0BAD for k in range(n // 4)})
    k = [poison(blk(i) + 32, 0x100)]
    if i + 1 < 6 and not used[i + 1]:
        k.append(poison(blk(i + 1), 32))
    if i > 0 and not used[i - 1]:
        k.append(poison(blk(i), 32))
    return [L.kid(D, L.RECV, [L.LOCK, 0, 1])] + k + [L.kid(D, L.SEND, [L.LOCK, 0, 0])]


def scene(D, k, bound, note, samples, back, select, enabled, v1, v2, reloc_header=0, reloc_samples=0, used=(1, 1, 1, 1, 1, 1), image_block=2, data_block=4,
          port=1, file=2, length=0x810, loaded=0):
    """k: pool index (slot, entry, note); bound: the entry has a ghost block handle; note: it has a note handle; samples: it has a samples handle;
    enabled: the note's load leaves an image; v1 / v2: the results of the two pak_block_verify calls"""
    m = L.Mem()
    out = {}
    slot = L.ENTRY_SLOTS + 4 * k
    entry = L.ENTRIES + 44 * ((k * 5) % 60)
    nh = L.NOTE_H + 4 * k
    nt = L.NOTES + 76 * k
    hi = SLOTS + 4 * 8                      # the ghost block handle (a slot of the heap's table), its word the header
    old_hs = SLOTS + 4 * image_block        # the samples handle: a slot of the table whose block the release frees
    m.put(slot, entry)
    m.put(entry + 4, nh if note else 0)
    m.put(entry + 36, old_hs if samples else 0)
    m.put(entry + 40, hi if bound else 0)
    m.put(nh, nt)
    m.put(nt + 64, length)
    m.put(nt + 16, (port << 24) | (file << 16))
    seat = L.PAKS + 772 * port + 100 + 40 * file + 34
    m.setbyte(seat, 1)
    L.header(m, MENU, buffer=0x1234, name='OLDGHOST')
    if bound:
        m.put(hi, MENU)
    released = bound and note and samples
    used = list(used)
    heap(m, used)
    # the note's old image block (freed by the release when it has a samples handle and a note)
    has_old_image = bool(released)
    m.put(nt + 72, (blk(data_block) + 32) if has_old_image else 0)
    kids = []
    if bound and not note:
        if back:
            kids.append(L.kid(D, L.LOAD_INFLATE, [slot], 0))
        return {'args': [slot, back, select], 'words': dict(m.w), 'kids': kids}
    if bound and note and samples:
        kids += free_kids(D, used, image_block)
        used[image_block] = 0
        if has_old_image:
            kids += free_kids(D, used, data_block)
    # pak_note_load answers with the image it loaded: a handle slot (hsn) whose word is the block (blkn), a ghost header there
    hsn = L.FREE + 0x400 + 8 * k
    blkn = L.FREE + 0x3000 + 0x200 * k
    new = L.Mem()
    L.header(new, blkn, buffer=0x7777, loaded=loaded, name='NEWGHOST', bytes=0x60, samples_bytes=0x90, tail=12)
    chg = {}
    if enabled:                           # a load that leaves no image changes nothing the model holds
        chg = {hsn: blkn, nt + 72: hsn}
        chg.update(L.words_of(new, blkn, 22))
    kids.append(L.kid(D, L.NOTE_LOAD, [nh, 0, length], 0, chg))
    if not enabled:
        return {'args': [slot, back, select], 'words': dict(m.w), 'kids': kids}
    kids.append(L.kid(D, L.BLOCK_VERIFY, [slot, 0, 1], v1))
    if v1:
        kids.append(L.kid(D, L.BLOCK_VERIFY, [slot, 1, 1], v2))
        if not v2:
            return {'args': [slot, back, select], 'words': dict(m.w), 'kids': kids}
    cur_hs = old_hs if (samples and not (bound and note)) else 0     # the samples handle the entry holds when nothing released it
    cur_blk = blkn
    if back:
        hs2 = L.FREE + 0x10400 + 8 * k
        pay = L.FREE + 0x50000 + 0x400 * k
        chg = {entry + 36: hs2, blkn + 76: pay}
        if select:                        # the word of the samples handle is read only by the select path (the model holds it only there)
            chg[hs2] = pay
        # the block's header: the loaded flag (byte +5) is set, the entry count (+84) is the inflated length / 3
        w4 = new.get(blkn + 4)
        chg[blkn + 4] = (w4 & 0xFF00FFFF) | (1 << 16)
        chg[blkn + 84] = 4
        kids.append(L.kid(D, L.LOAD_INFLATE, [slot], 0, chg))
        cur_hs = hs2
        samples_word = pay
    else:
        samples_word = 0
        if samples and not (bound and note):
            m.put(old_hs, L.FREE + 0x60000)
            samples_word = L.FREE + 0x60000
    if select:
        if cur_hs == 0:
            return None                  # the original reads address 0: out of the function's domain
        kids.append(L.kid(D, L.BLOCK_RESIZE, [hsn, 88], 0))
        if reloc_header:
            blkm = L.FREE + 0x4000 + 0x200 * k
            moved = L.Mem()
            moved.w = dict(new.w)
            kids.append(L.kid(D, L.BLOCK_RELOCATE, [hsn], 0, {hsn: blkm, **L.words_of(moved, blkm, 22)}))
        else:
            kids.append(L.kid(D, L.BLOCK_RELOCATE, [hsn], 0))
        if reloc_samples:
            kids.append(L.kid(D, L.BLOCK_RELOCATE, [cur_hs], 0, {cur_hs: L.FREE + 0x70000}))
        else:
            kids.append(L.kid(D, L.BLOCK_RELOCATE, [cur_hs], 0))
    return {'args': [slot, back, select], 'words': dict(m.w), 'kids': kids}


def seeds(D):
    out = []
    k = 0
    S = lambda *a, **kw: out.append(scene(D, len(out) % 60, *a, **kw))
    # bound, no note: 1
    for back in (0, 1):
        S(1, 0, 0, back, 0, 0, 0, 0)
        S(1, 0, 1, back, 1, 0, 0, 0)
    # no image: load only
    for note_enabled in (0, 1):
        S(0, 1, 0, 0, 0, note_enabled, 0, 0)
    for back in (0, 1):
        for select in (0, 1):
            for v1, v2 in ((0, 0), (1, 1), (1, 0)):
                for samples in (0, 1):
                    for rh, rs in ((0, 0), (1, 0), (0, 1), (1, 1)):
                        if not select and (rh or rs):
                            continue
                        s = scene(D, len(out) % 60, 0, 1, samples, back, select, 1, v1, v2, rh, rs)
                        if s is not None:
                            out.append(s)
    # bound with a note: the release path on the heap, free or used neighbours
    for used, ib, db in (((1, 1, 1, 1, 1, 1), 2, 4), ((1, 1, 1, 0, 1, 1), 2, 4), ((1, 1, 0, 1, 1, 1), 3, 4), ((1, 1, 0, 1, 0, 1), 3, 5), ((1, 1, 1, 1, 1, 0), 2, 5)):
        for back, select in ((0, 0), (1, 0), (1, 1)):
            for v1, v2 in ((0, 0), (1, 1), (1, 0)):
                s = scene(D, len(out) % 60, 1, 1, 1, back, select, 1, v1, v2, 0, 0, used=used, image_block=ib, data_block=db)
                if s is not None:
                    out.append(s)
    # bound with a note but no samples handle: nothing released, the bound handle is replaced
    for back in (0, 1):
        for enabled in (0, 1):
            s = scene(D, len(out) % 60, 1, 1, 0, back, 0, enabled, 0, 0)
            if s is not None:
                out.append(s)
    return [s for s in out if s is not None]


def back_select_seeds(D):
    """ghost_slot_bind_back_select: the call ghost_slot_bind(h, 1, 1) and its result"""
    out = []
    for k in (0, 7, 63):
        for ret in (0, 1, 2, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000):
            slot = L.ENTRY_SLOTS + 4 * k
            m = L.Mem()
            m.put(slot, L.ENTRIES + 44 * k)
            out.append({'args': [slot], 'words': dict(m.w), 'kids': [L.kid(D, L.SLOT_BIND, [slot, 1, 1], ret)]})
    return out
