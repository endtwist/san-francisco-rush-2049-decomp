"""Seeds for pak_ghost_compress (0x800CC50C): no session calls it. arg0 is the ghost header of the race (sample buffer +76, entry count +84, the player, mode,
name, ident words and score the pak entry copies); arg1 the byte the page count goes to (0x803BA7EB, ghost_entry_pages). The stride of the sample
arrays comes from the six-entry table 0x80111754 at the track index (0x8014978C) and the tick rate 0x8002AFB4 (several tracks, tick rates and counts,
including a count of zero); the original's callees answer: memmove of the three arrays, the checksum, heap_alloc_top for the packed bytes, deflate_mem
(results below, at and above the raw length), the lock around two heap_free calls, pak_entry_alloc (a slot and entry of the pool), memset of the entry,
heap_handle_alloc for the new block, memcpy of the header, two checksums, the payload copy, the four-register memcpy of the name and heap_block_size
(pages of 256 bytes: 0 .. 3 and the byte's sign boundary at 128 pages). Entry only; the reference records the result (seed_cases.py)."""
import struct
import r5_u2_ghost_lib as L

TEMPLATE = {'addr': 0x800CC50C, 'sym': b'pak_ghost_compress', 'ret': 'i', 'sp': 0x8081A000}
TABLE, TRACK, TPS = 0x80111754, 0x8014978C, 0x8002AFB4
OUT = 0x803BA7E8                      # the word that holds ghost_entry_pages (byte 3)
OUT_BYTE = 0x803BA7EB


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def stride_of(table, tps):
    t = f32(f32(table) + 10.0)
    return int(f32(t * f32(tps)))          # (s32) truncation toward zero


def seeds(D):
    out = []
    n_seed = 0
    for track, table, tps, count in ((0, 30.0, 60.0, 5), (1, 12.5, 59.94, 17), (5, 0.25, 30.0, 0), (3, 120.0, 60.0, 40), (2, 55.5, 25.0, 3)):
        for packed_len in (0, 7, 3 * count, 3 * count + 21):
            for pages_size in (0, 1, 255, 256, 257, 700, 32767, 32768, 65535):
                if pages_size not in (0, 256, 257, 32768) and packed_len not in (0, 7):
                    continue
                n_seed += 1
                m = L.Mem()
                H0 = L.FREE + 0x4000 + 0x200 * (n_seed % 30)
                samples = L.FREE + 0x40000 + 0x1000 * (n_seed % 20)
                tmp = L.FREE + 0x80000 + 0x1000 * (n_seed % 10)
                slot_i = n_seed % 60
                slot = L.ENTRY_SLOTS + 4 * slot_i
                entry = L.ENTRIES + 44 * ((slot_i * 7) % 60)
                handle = L.FREE + 0x90040 + 8 * n_seed
                block2 = L.FREE + 0xA0000 + 0x400 * (n_seed % 20)
                m.setbyte(TRACK, track)
                m.put(TABLE + 4 * track, L.f32bits(table))
                m.put(TPS, L.f32bits(tps))
                m.put(slot, entry)
                m.put(entry, 0x12345678)             # words the memset clears
                m.put(entry + 4, 0x23456789)
                m.put(entry + 40, L.FREE)
                L.header(m, H0, buffer=samples, tail=count, player=(n_seed % 6) - 1, mode=n_seed % 3, name='GH%dNAME' % n_seed,
                         ident_a=0x11110000 + n_seed, ident_b=0x22220000 + n_seed, score=5.5 + n_seed / 8.0, fmt=0, w36=0x0102 + n_seed,
                         bytes=0x99, samples_bytes=0x77, stream_sum=0x1111, samples_sum=0x2222, head=0x31, checksum=0x4444)
                m.put(OUT, 0x55667788)
                stride = stride_of(table, tps)
                total = 3 * count
                after = {}
                # the memmove calls: the destination is the first array's end, then the second's
                kids = [L.kid(D, L.MEMMOVE, [samples + count, samples + (stride & 0xFFFFFFFF), count], samples + count),
                        L.kid(D, L.MEMMOVE, [samples + 2 * count, samples + ((stride * 2) & 0xFFFFFFFF), count], samples + 2 * count),
                        L.kid(D, L.CHECKSUM, [samples, total], 0xABC0 + n_seed),
                        L.kid(D, L.HEAP_ALLOC_TOP, [0, total], tmp),
                        L.kid(D, L.DEFLATE, [samples, total, tmp, total, 9, 10, 4], packed_len),
                        L.kid(D, L.RECV, [L.LOCK, 0, 1]),
                        L.kid(D, L.HEAP_FREE, [samples, 0]),
                        L.kid(D, L.SEND, [L.LOCK, 0, 0]),
                        L.kid(D, L.ENTRY_ALLOC, [], slot),
                        L.kid(D, L.MEMSET, [entry, 0, 44], entry, {entry + 4 * i: 0 for i in range(11)})]
                # the header copy: arg0 as it is at that point (+36 halfword cleared, +76 zero)
                copy = L.Mem()
                copy.w = dict(m.w)
                copy.half(H0 + 36, 0)
                copy.put(H0 + L.H_BUFFER, 0)
                hdr = {block2 + 4 * i: copy.get(H0 + 4 * i) for i in range(22)}
                kids.append(L.kid(D, L.HANDLE_ALLOC, [0, packed_len + 88], handle, {handle: block2}))
                kids.append(L.kid(D, L.MEMCPY, [block2, H0, 88], block2, hdr))
                # the block after the function wrote its fields
                blk = L.Mem()
                blk.w = dict(hdr)
                blk.setbyte(block2 + 4, 17)
                blk.put(block2 + 76, 0)
                blk.put(block2 + 80, 0)
                blk.put(block2 + 84, 0)
                blk.put(block2 + 60, packed_len)
                blk.put(block2 + 64, total)
                kids.append(L.kid(D, L.CHECKSUM, [block2 + 4, 64], 0xBCD0 + n_seed))
                kids.append(L.kid(D, L.CHECKSUM, [tmp, packed_len], 0xCDE0 + n_seed))
                kids.append(L.kid(D, L.MEMCPY, [block2 + 88, tmp, packed_len], block2 + 88))
                kids.append(L.kid(D, L.RECV, [L.LOCK, 0, 1]))
                kids.append(L.kid(D, L.HEAP_FREE, [tmp, 0]))
                kids.append(L.kid(D, L.SEND, [L.LOCK, 0, 0]))
                # the entry: +8 / +9 from the block's +6 / +7, the name words copied by the four-register memcpy
                ent = L.Mem()
                ent.w = {entry + 4 * i: 0 for i in range(11)}
                ent.setbyte(entry + 8, blk_byte(hdr, block2 + 6))
                ent.setbyte(entry + 9, blk_byte(hdr, block2 + 7))
                for i in range(13):
                    ent.setbyte(entry + 10 + i, blk_byte(hdr, block2 + 22 + i))
                kids.append(L.kid(D, 0x80007C68, [entry + 10, block2 + 22, 13, handle], entry + 10, {entry + 8 + 4 * i: ent.get(entry + 8 + 4 * i) for i in range(4)}))
                kids.append(L.kid(D, L.BLOCK_SIZE, [handle], pages_size))
                out.append({'args': [H0, OUT_BYTE], 'words': dict(m.w), 'kids': kids})
    return out


def blk_byte(words, a):
    return (words.get(a & ~3, 0) >> (24 - 8 * (a & 3))) & 0xFF
