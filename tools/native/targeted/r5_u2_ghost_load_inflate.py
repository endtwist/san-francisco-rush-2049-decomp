"""Seeds for ghost_load_inflate (0x800CBE08): no session calls it. A slot of the entry pool, its entry with the ghost block handle (+40) and a samples handle
(+36: none or an old one); the block with a sample buffer already (nothing happens) or without (heap_handle_alloc for samples_bytes, inflate_ram of the stream at
+88 for `bytes`, pak_block_checksum of the buffer); inflate results 0, 1, 3, 7, 9, 300 and the negative -1 / -5 (n / 3 truncates toward zero), the loaded flag
already set or not, several entries of the pool, and a buffer pointer word with the high bit set. Entry only; the reference records the result (seed_cases.py)."""
import r5_u2_ghost_lib as L

TEMPLATE = {'addr': 0x800CBE08, 'sym': b'ghost_load_inflate', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    out = []
    n_seed = 0
    for entry_i, slot_i in ((0, 0), (5, 9), (63, 63)):
        for have_buffer in (0, 1):
            for inflated in (0, 1, 3, 7, 9, 300, -1, -5):
                if have_buffer and inflated != 3:
                    continue
                for old_samples in (0, 1):
                    for loaded in (0, 1):
                        n_seed += 1
                        m = L.Mem()
                        slot = L.ENTRY_SLOTS + 4 * slot_i
                        entry = L.ENTRIES + 44 * entry_i
                        image_h = L.FREE + 0x40 + 8 * n_seed
                        block = L.FREE + 0x2000 + 0x200 * (n_seed % 40)
                        samples_h = L.FREE + 0x10040 + 8 * n_seed
                        payload = L.FREE + 0x40000 + 0x400 * (n_seed % 30)
                        old_h = L.FREE + 0x11000 + 8 * (n_seed % 5)
                        m.put(slot, entry)
                        m.put(entry + 40, image_h)
                        m.put(entry + 36, old_h if old_samples else 0)
                        m.put(image_h, block)
                        bytes_ = 40 + 16 * (n_seed % 7)
                        sb = 3 * (4 + (n_seed % 9))
                        L.header(m, block, loaded=loaded, bytes=bytes_, samples_bytes=sb, buffer=(L.FREE + 0x60000 + 64 * (n_seed % 4)) if have_buffer else 0,
                                 tail=7, name='GHOST%d' % n_seed)
                        kids = []
                        if not have_buffer:
                            kids.append(L.kid(D, L.HANDLE_ALLOC, [0, sb], samples_h, {samples_h: payload}))
                            kids.append(L.kid(D, L.INFLATE, [block + 88, bytes_, payload], inflated))
                            kids.append(L.kid(D, L.CHECKSUM, [payload, inflated], 0x5000 + n_seed))
                        out.append({'args': [slot], 'words': dict(m.w), 'kids': kids})
    return out
