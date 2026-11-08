"""Rush 2049 ROM resource table (decoded from the game's loader, ROM-only).

Loader 0x80097164 (resident thread 0x800992AC; request API 0x80097798(id, ...)):
    method = *(u32*)(0x80123564 + 4*id)   0 = raw PI DMA (osPiStartDma 0x80008630)
                                          1 = LZSS  (0x80002660 -> 0x80004AFC)
                                          2 = raw DEFLATE (0x800026C0 -> inflate 0x80006814)
    rom    = *(u32*)(0x8011B5BC + 4*id)
    size   = *(u32*)(0x8002E580 + 4*id)   (decompressed size; boot data)
    flag   = *(u8 *)(0x801234AC + id)     (copied to request byte +3 by 0x800972C4)
Request records: 64 x 20 B at 0x80156D38 (+6 id, +5 indirect-dest flag, +0xC dest, +8 handle).
"""
import zlib, struct
import romimg

ADDR_TBL, SIZE_TBL, METH_TBL, FLAG_TBL = 0x8011B5BC, 0x8002E580, 0x80123564, 0x801234AC
N_RES = 183
METHODS = {0: 'raw', 1: 'lzss', 2: 'deflate'}

def lzss(r, off, size):
    """Port of 0x80004AFC: flag byte LSB-first, 1 = literal; else b0,b1: dist=((b0&0xF0)<<4)|b1, len=(b0&0xF)+2;
    dist==0 && (b0&0xF)==0 terminates. Returns (data, consumed)."""
    out = bytearray(); i = off; flags = 0; nb = 0
    while True:
        if nb == 0:
            flags = r[i]; i += 1; nb = 8
        bit = flags & 1; flags >>= 1; nb -= 1
        if bit:
            out.append(r[i]); i += 1
        else:
            b0, b1 = r[i], r[i + 1]; i += 2
            dist = (((b0 & 0xF0) << 4) + b1) & 0xFFF; n = b0 & 0xF
            if dist == 0 and n == 0:
                break
            s = len(out) - dist
            for k in range(n + 2):
                out.append(out[s + k])
        if len(out) > size + 0x10000:
            raise ValueError('lzss overrun at 0x%X' % off)
    return bytes(out), i - off

def load(img=None):
    img = img or romimg.Image()
    res = []
    for i in range(N_RES):
        res.append(dict(id=i, rom=img.w(ADDR_TBL + 4 * i), size=img.w(SIZE_TBL + 4 * i),
                        method=img.w(METH_TBL + 4 * i), flag=img.read(FLAG_TBL + i, 1)[0]))
    return img, res

def decode(r, e):
    """Returns (data, consumed ROM bytes)."""
    if e['method'] == 0:
        return r[e['rom']:e['rom'] + e['size']], e['size']
    if e['method'] == 1:
        return lzss(r, e['rom'], e['size'])
    d, used = romimg.inflate_at(r, e['rom'], max(e['size'] * 2, 0x10000) + 0x1000)
    return d, used
