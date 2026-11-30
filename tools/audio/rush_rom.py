#!/usr/bin/env python3
"""Rush 2049 (N64, USA) ROM file system: file table + the game's two codecs.

Everything here is read from the ROM alone (no RDRAM dumps):

* main code segment = raw DEFLATE stream at ROM 0xB0CB10, inflated to vram
  0x80086A50 (; same codec as inflate_rom 0x80006814).
* ROM file offset table: 183 x u32 at 0x8011B5BC (main segment data).
  File i occupies [tbl[i], tbl[i+1]); the last file runs to 0xB038E0+.
* file load type table: 183 x u32 at 0x80123564 (main segment data), read by
  the file loader res_load:
      0 -> raw PI DMA                (osPiStartDma)
      1 -> func_80002660 -> func_80004AFC  (the game's LZ, "rush LZ" below)
      2 -> func_800026C0 -> inflate_rom 0x80006814 (raw DEFLATE)
* decompressed size table: 183 x u32 at 0x8002E580 (boot segment data,
  ROM offset 0x1000 + (0x8002E580 - 0x80000400) = 0x2F180).

rush LZ (func_80004AFC, decompiled 1:1 in game/audio/rush_lz.c):
  flag byte, consumed LSB first; bit 1 = literal byte, bit 0 = match.
  match = 2 bytes a,b: dist = ((a & 0xF0) << 4) | b  (12 bit),
                       len  = (a & 0x0F) + 2.
  a match with dist == 0 and len nibble == 0 ends the stream.
  Validated: files 6/7/8 decompress to the MusyX proj/pool/sdir resident in
  RDRAM (pool byte-exact; proj/sdir differ only in fields the driver patches
  at load time) -- see references/audio-musyx.md.
"""
import os
import struct
import zlib

DEFAULT_ROM = os.environ.get("GC_ROM", os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..",
                                                   "San Francisco Rush 2049 (USA).z64"))

MAIN_ROM = 0xB0CB10
MAIN_VRAM = 0x80086A50
BOOT_ROM = 0x1000
BOOT_VRAM = 0x80000400

FILE_TABLE_VRAM = 0x8011B5BC     # main segment
FILE_TYPE_VRAM = 0x80123564      # main segment
FILE_SIZE_VRAM = 0x8002E580      # boot segment (raw in ROM)
NUM_FILES = 183


class RushLZError(Exception):
    pass


def rush_lz_decompress(src, expected_size=None):
    """Port of func_80004AFC. Returns bytes. Stops at the end marker."""
    out = bytearray()
    pos = 0
    n = len(src)
    while True:
        if pos >= n:
            raise RushLZError("ran out of input before end marker")
        flags = src[pos]
        pos += 1
        for _ in range(8):
            if flags & 1:
                out.append(src[pos])
                pos += 1
            else:
                a = src[pos]
                b = src[pos + 1]
                pos += 2
                dist = (((a & 0xF0) << 4) + b) & 0xFFF
                cnt = a & 0x0F
                if dist == 0 and cnt == 0:
                    if expected_size is not None and len(out) != expected_size:
                        raise RushLZError(
                            "size %#x != expected %#x" % (len(out), expected_size))
                    return bytes(out)
                if dist == 0 or dist > len(out):
                    # the ROM code would read uninitialised memory here
                    raise RushLZError("match distance %d at out %#x" % (dist, len(out)))
                for _ in range(cnt + 2):
                    out.append(out[-dist])
            flags >>= 1


class RushROM:
    def __init__(self, path=DEFAULT_ROM, data=None):
        """data: the cartridge bytes in big-endian (.z64) order, read from path when None."""
        self.rom = data if data is not None else open(path, "rb").read()
        if len(self.rom) != 0xC00000:
            raise ValueError("unexpected ROM size %#x" % len(self.rom))
        z = zlib.decompressobj(-15)
        self.main = z.decompress(self.rom[MAIN_ROM:MAIN_ROM + 0x100000])
        if not z.eof or len(self.main) != 647072:
            raise ValueError("main segment inflate failed")
        self.file_offsets = list(struct.unpack_from(
            ">%dI" % NUM_FILES, self.main, FILE_TABLE_VRAM - MAIN_VRAM))
        self.file_types = list(struct.unpack_from(
            ">%dI" % NUM_FILES, self.main, FILE_TYPE_VRAM - MAIN_VRAM))
        self.file_sizes = list(struct.unpack_from(
            ">%dI" % NUM_FILES, self.rom, BOOT_ROM + FILE_SIZE_VRAM - BOOT_VRAM))

    def main_u32(self, vram):
        return struct.unpack_from(">I", self.main, vram - MAIN_VRAM)[0]

    def file_span(self, i):
        start = self.file_offsets[i]
        end = self.file_offsets[i + 1] if i + 1 < NUM_FILES else len(self.rom)
        return start, end

    def load_file(self, i):
        """Load file i exactly as res_load would (decoded bytes)."""
        start, end = self.file_span(i)
        t = self.file_types[i]
        size = self.file_sizes[i]
        if t == 0:
            return self.rom[start:start + size]
        if t == 1:
            return rush_lz_decompress(self.rom[start:end], size)
        if t == 2:
            z = zlib.decompressobj(-15)
            out = z.decompress(self.rom[start:end])
            if len(out) != size:
                raise ValueError("file %d inflate size %#x != %#x" % (i, len(out), size))
            return out
        raise ValueError("file %d: unknown type %d" % (i, t))


if __name__ == "__main__":
    import sys
    r = RushROM(sys.argv[1] if len(sys.argv) > 1 else DEFAULT_ROM)
    for i in range(NUM_FILES):
        s, e = r.file_span(i)
        print("%3d type=%d rom=%06x..%06x size=%#x" % (i, r.file_types[i], s, e, r.file_sizes[i]))
