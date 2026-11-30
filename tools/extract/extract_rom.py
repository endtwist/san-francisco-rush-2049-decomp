#!/usr/bin/env python3
"""Extracts the game data from your own San Francisco Rush 2049 (USA) cartridge image.

usage: extract_rom.py [ROM] [--out RESDIR] [--assets DIR | --no-assets] [--quiet]
       extract_rom.py --find        print the ROM it would use and exit

ROM: the argument, else $GC_ROM, else the first *.z64 / *.n64 / *.v64 in the repository root, then in
~/Downloads, that is the USA release. All three byte orders are accepted; the image is checked against
the SHA-1 of the USA release after converting it to big-endian (.z64) order.

RESDIR (default Rush2049-Mac/Resources) receives:
  data/   every cartridge read the game makes: the 183 resources, the data sections of the code images
          and data/MANIFEST.txt (tools/standalone/extract.py; references/rom-and-resources.md)
  ui/     the two menu fonts of the host's debug overlay (font_*.png, font_metrics.json), cut from the
          font resources 32 / 35 and their metrics 48 / 51
and DIR (default assets/; --no-assets skips it, the apps do not read it):
  audio/  the MusyX banks, songs and the 195 samples as WAV (tools/audio/extract_audio.py)
  cut/    the cartridge content no load path reaches (tools/census/extract_cut.py)

Running it again rewrites the same files. Needs only Python 3 (standard library).
"""
import glob, hashlib, json, os, struct, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'standalone'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'census'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'audio'))

USA_SHA1 = '3f99351d7bb61656614bdb2aa1a90cfe55d1922c'   # big-endian (.z64) image, 12 MB
ROM_SIZE = 0xC00000
EXTS = ('.z64', '.n64', '.v64')
REGIONS = {'E': 'USA', 'P': 'Europe', 'J': 'Japan', 'D': 'Germany', 'F': 'France', 'I': 'Italy', 'S': 'Spain'}


class RomError(Exception):
    pass


def to_z64(b):
    """The image in big-endian order, from .z64 (80 37 12 40), .v64 (byte-swapped) or .n64 (word-swapped)."""
    magic = b[:4]
    if magic == b'\x80\x37\x12\x40':
        return b
    if magic == b'\x37\x80\x40\x12':
        a = bytearray(b)
        a[0::2], a[1::2] = b[1::2], b[0::2]
        return bytes(a)
    if magic == b'\x40\x12\x37\x80':
        a = bytearray(b)
        a[0::4], a[1::4], a[2::4], a[3::4] = b[3::4], b[2::4], b[1::4], b[0::4]
        return bytes(a)
    raise RomError('not an N64 cartridge image (unknown header)')


def load_rom(path):
    """The verified big-endian image of PATH, or RomError with a message for the user."""
    try:
        raw = open(path, 'rb').read()
    except OSError as e:
        raise RomError('cannot read it (%s)' % e.strerror)
    r = to_z64(raw)
    if hashlib.sha1(r).hexdigest() == USA_SHA1:
        return r
    title = r[0x20:0x34].decode('ascii', 'replace').strip()
    if title.startswith('Rush 2049') or 'RUSH' in title.upper():
        region = REGIONS.get(chr(r[0x3E]), 'unknown region')
        if r[0x3E:0x3F] != b'E':
            raise RomError('this is the %s release of Rush 2049; the decompilation needs the USA release' % region)
        raise RomError('this looks like Rush 2049 (USA), but the dump does not match the released cartridge '
                       '(bad or modified dump: %d bytes, SHA-1 %s)' % (len(raw), hashlib.sha1(r).hexdigest()))
    raise RomError('this is not San Francisco Rush 2049 (cartridge title "%s")' % title)


def candidates():
    if os.environ.get('GC_ROM'):
        yield os.environ['GC_ROM']
    for d in (ROOT, os.path.expanduser('~/Downloads')):
        for p in sorted(glob.glob(os.path.join(glob.escape(d), '*'))):
            if p.lower().endswith(EXTS) and os.path.isfile(p):
                yield p


def find_rom():
    """(path, image) of the first USA image found, or RomError listing what was tried."""
    tried = []
    for p in candidates():
        try:
            return p, load_rom(p)
        except RomError as e:
            tried.append('  %s: %s' % (p, e))
    if tried:
        raise RomError('no San Francisco Rush 2049 (USA) ROM among:\n' + '\n'.join(tried))
    raise RomError('no ROM found. Put your San Francisco Rush 2049 (USA) cartridge image (.z64, .n64 or .v64) '
                   'in the repository folder or in ~/Downloads, or pass its path: ./extract.sh path/to/rom.z64')


# --- the debug overlay's fonts (Rush2049-Mac/Sources/UI/ROMFont.swift, Rush2049-Win/src/overlay.c)
# A font resource is an OBJS block whose image (4-bit intensity, 96 texels = 48 bytes a row) starts at
# byte 8; bank 1 follows bank 0. Its metrics resource holds 12-byte glyph records [code][bank][x0][y0][x1][y1]
# from byte 0x14 (references/display-lists-and-textures.md "2D drawing"). The sheet heights are those of
# the original sheets; rows past the end of the resource are written as 0 (no glyph box reaches them).
FONTS = (  # (sheet, image resource, metrics resource, bank heights)
    ('big', '035_font_aero_plain16', '051_fontmetrics_aero_plain16', (83, 89)),
    ('small', '032_font_aero_plain12', '048_fontmetrics_aero_plain12', (85, 85)),
)
ROW = 48


def png_gray(w, h, pix):
    """An 8-bit grayscale PNG (one byte a texel, the intensity 0-15 as is)."""
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xFFFFFFFF)
    raw = b''.join(b'\0' + pix[y * w:(y + 1) * w] for y in range(h))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def write_fonts(resdir):
    res = os.path.join(resdir, 'data', 'res')
    ui = os.path.join(resdir, 'ui')
    os.makedirs(ui, exist_ok=True)
    metrics, n = {}, 0
    for sheet, img_id, met_id, heights in FONTS:
        img = open(os.path.join(res, img_id + '.bin'), 'rb').read()
        met = open(os.path.join(res, met_id + '.bin'), 'rb').read()
        glyphs = {}
        for o in range(0x14, len(met) - 11, 12):
            code, bank, x0, y0, x1, y1 = met[o:o + 6]
            if code >= 33:   # every glyph: the 19 accented ones (codes above 126) too
                glyphs[str(code)] = {'bank': bank, 'x0': x0, 'y0': y0, 'x1': x1, 'y1': y1}
        metrics[sheet] = glyphs
        used = {g['bank'] for g in glyphs.values()}
        off = 8
        for bank, h in enumerate(heights):
            packed = img[off:off + h * ROW] if bank in used else b''
            packed += bytes(h * ROW - len(packed))
            pix = bytes(v for b in packed for v in (b >> 4, b & 15))
            open(os.path.join(ui, 'font_%s%d.png' % (sheet, bank)), 'wb').write(png_gray(96, h, pix))
            off += h * ROW
            n += 1
    open(os.path.join(ui, 'font_metrics.json'), 'w', newline='\n').write(json.dumps(metrics))
    return n + 1


def main(argv):
    args = [a for a in argv[1:] if not a.startswith('--')]
    out = os.path.join(ROOT, 'Rush2049-Mac', 'Resources')
    assets = None if '--no-assets' in argv else os.path.join(ROOT, 'assets')
    for opt in ('--out', '--assets'):
        if opt in argv:
            v = argv[argv.index(opt) + 1]
            args.remove(v)
            if opt == '--out':
                out = v
            else:
                assets = v
    quiet = '--quiet' in argv
    if '-h' in argv or '--help' in argv or len(args) > 1:
        print(__doc__)
        return 0 if len(args) <= 1 else 2
    try:
        if args:
            path, rom = args[0], load_rom(args[0])
        else:
            path, rom = find_rom()
    except RomError as e:
        msg = str(e) if not args else '%s: %s' % (args[0], e)
        print('extract: ' + msg, file=sys.stderr)
        return 1
    if '--find' in argv:
        print(path)
        return 0
    import extract
    s = extract.write(out, rom)
    nfont = write_fonts(out)
    if not quiet:
        print('ROM:       %s (San Francisco Rush 2049, USA)' % path)
        print('game data: %d files, %.1f MB -> %s' % (s['files'], s['bytes'] / 1e6, s['dir']))
        print('fonts:     %d files -> %s' % (nfont, os.path.join(out, 'ui')))
    if assets:
        import extract_audio, extract_cut, rush_rom
        na = extract_audio.write(rush_rom.RushROM(data=rom), os.path.join(assets, 'audio'), quiet=True)
        nc = extract_cut.main(os.path.join(assets, 'cut'), rom, quiet=True)
        if not quiet:
            print('audio:     %d files -> %s' % (na, os.path.join(assets, 'audio')))
            print('cut:       %d files -> %s' % (nc, os.path.join(assets, 'cut')))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
