"""Helpers of the round 5 seeds of the ghost slot chain (r5_u2_*.py): ghost_load_inflate, ghost_slot_bind (and ghost_slot_bind_back_select),
pak_ghost_compress. The record the chain walks is a slot of the pak entry pool (0x8013F1F8, 4 bytes) whose word is an entry (0x8013F390, 44 bytes):
+4 the note handle (pool 0x80144C60), +36 the handle slot of the inflated samples, +40 the handle slot of the ghost block (an 88-byte header: +0
checksum word, +4 format byte, +5 loaded flag, +6 player, +7 mode, +22 name, +40 / +44 ident words, +56 score, +60 length of the deflated stream, +64
length of the inflated samples, +68 / +72 checksums, +76 sample buffer, +84 entry count). A handle slot is a word of a heap handle table whose value is the
payload address; here they sit at plain addresses (the model makes them objects on demand). Entry only: the reference records exit words, return
values and calls (seed_cases.py); the callee log declares what the original's callees answer and change.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2_b7_save as S  # noqa: E402

ENTRY_SLOTS = 0x8013F1F8
ENTRIES = 0x8013F390
NOTE_H = 0x80144C60
NOTES = 0x80144DC0
PAKS = 0x80144030
LOCK = 0x80152770
FREE = 0x80600000          # no root of the native model covers 0x804DECE4 .. 0x807B8480: objects made there start from the image alone

RECV, SEND = S.RECV, S.SEND
POISON = S.POISON
HEAP_FREE = S.HEAP_FREE
MEMCPY = S.MEMCPY
MEMMOVE = S.MEMMOVE
MEMSET = 0x80002790
HANDLE_ALLOC = S.HANDLE_ALLOC
HEAP_ALLOC_TOP = 0x800CC3C0
DEFLATE = 0x800AAE68
INFLATE = 0x8000697C
CHECKSUM = 0x800B466C
NOTE_LOAD = 0x800A2990
BLOCK_VERIFY = 0x800C7110
BLOCK_RESIZE = 0x800CBBD4
BLOCK_RELOCATE = 0x800CB9D0
ENTRY_ALLOC = 0x800C7200
BLOCK_SIZE = 0x8009731C
LOAD_INFLATE = 0x800CBE08
SLOT_BIND = 0x800CBF2C

Mem = S.Mem
kid = S.kid
f32bits = S.f32bits

# the header offsets
H_SUM, H_FORMAT, H_LOADED, H_PLAYER, H_MODE, H_NAME = 0, 4, 5, 6, 7, 22
H_IDENT_A, H_IDENT_B, H_SCORE, H_BYTES, H_SAMPLES_BYTES, H_STREAM_SUM, H_SAMPLES_SUM, H_BUFFER, H_HEAD, H_TAIL = 40, 44, 56, 60, 64, 68, 72, 76, 80, 84


def header(m, base, **kw):
    """write the fields of a ghost header at `base` into the memory image: the fields not given stay zero"""
    f = dict(checksum=0, fmt=0x11, loaded=0, player=0, mode=0, name='', ident_a=0, ident_b=0, score=0.0, bytes=0, samples_bytes=0,
             stream_sum=0, samples_sum=0, buffer=0, head=0, tail=0, w36=0)
    f.update(kw)
    m.put(base + H_SUM, f['checksum'])
    m.setbyte(base + H_FORMAT, f['fmt'])
    m.setbyte(base + H_LOADED, f['loaded'])
    m.setbyte(base + H_PLAYER, f['player'])
    m.setbyte(base + H_MODE, f['mode'])
    data = (f['name'].encode() + b'\0' * 13)[:13]
    for i, c in enumerate(data):
        m.setbyte(base + H_NAME + i, c)
    m.half(base + 36, f['w36'])
    m.put(base + H_IDENT_A, f['ident_a'])
    m.put(base + H_IDENT_B, f['ident_b'])
    m.put(base + H_SCORE, f32bits(f['score']))
    m.put(base + H_BYTES, f['bytes'])
    m.put(base + H_SAMPLES_BYTES, f['samples_bytes'])
    m.put(base + H_STREAM_SUM, f['stream_sum'])
    m.put(base + H_SAMPLES_SUM, f['samples_sum'])
    m.put(base + H_BUFFER, f['buffer'])
    m.put(base + H_HEAD, f['head'])
    m.put(base + H_TAIL, f['tail'])


def words_of(m, base, n):
    """the n words of the memory image from base, as the {address: value} change a callee that copies them makes"""
    return {base + 4 * i: m.get(base + 4 * i) for i in range(n)}


def s32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v
