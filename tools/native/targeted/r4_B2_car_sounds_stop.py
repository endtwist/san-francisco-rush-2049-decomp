"""Seeds for car_sounds_stop (0x800D5524). The sessions call it with sound mode (Car +1996) 0 or 1 only, so the mode 2 block (the three impact layers
and the three impact handles) and the mix of live and empty handles are not reached by them. A seed states the car (slot +1990, mode +1996), the slot's
ready byte (0x8010FFC4 + slot) and the handles of the sets it stops: the sound set at 0x80140420 + 84 * slot (layers 0 and 1 at +4 and +24, the extra
layer at +64), the wheel layer at 0x80140640 + 20 * slot, the three impact layers at 0x801406C0 + 60 * slot + 20 * k, the impact handles at 0x80140AE0,
0x801407E0 and 0x801407C0 (+ 4 * slot). The callee log is written from the C: voice_release for modes other than 2, snd_free for mode 2, then
snd_layer_state_init of each layer; mode 2 adds the impact layers (snd_free) and the three impact handles. Entry only; the reference records the result.
The impact tables hold the four local players: mode 2 seeds use slots 0 to 3."""
TEMPLATE = {'addr': 0x800D5524, 'sym': b'car_sounds_stop', 'ret': 'v'}

CARS_BASE = 0x8014A250
READY, TOGGLE = 0x8010FFC4, 0x8010FFCC
SET, WHEEL, LAYERS = 0x80140420, 0x80140640, 0x801406C0
IMPACT, ITEM_E0, ITEM_C0 = 0x80140AE0, 0x801407E0, 0x801407C0
SND_FREE, VOICE_RELEASE, LAYER_INIT = 0x80091C04, 0x800BF024, 0x800D54BC


def put_byte(words, addr, val):
    w = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[w] = (words.get(w, 0) & ~(0xFF << sh)) | ((val & 0xFF) << sh)


def put16(words, addr, val):
    w = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[w] = (words.get(w, 0) & ~(0xFFFF << sh)) | ((val & 0xFFFF) << sh)


def seeds(D):
    out = []
    for slot in range(6):
        for ready in (1, 0, 0x80):
            for kind in (2, 0, 1, 3):
                if kind == 2 and slot > 3:
                    continue
                for mask in range(16):
                    for impact in (0, 1, 2):
                        if impact and kind != 2:
                            continue
                        if ready != 1 and (mask or impact):
                            continue
                        c = CARS_BASE + 2056 * slot
                        w = {}
                        put16(w, c + 1990, slot)
                        put_byte(w, c + 1996, kind)
                        put_byte(w, READY + slot, ready)
                        put_byte(w, TOGGLE + slot, 0x55)
                        s = SET + 84 * slot
                        h = lambda bit, v: v if mask & bit else -1
                        h0, h1, hx, hw = h(1, 0x11 + slot), h(2, 0x22 + slot), h(4, 0x33 + slot), h(8, 0x44 + slot)
                        w[s + 4], w[s + 24], w[s + 64] = h0 & 0xFFFFFFFF, h1 & 0xFFFFFFFF, hx & 0xFFFFFFFF
                        w[WHEEL + 20 * slot] = hw & 0xFFFFFFFF
                        lay = [(0x55 + k + slot) if impact == 1 else (-1 if impact == 2 else 0) for k in range(3)]
                        ih = [(0x66 + slot, 0x77 + slot, 0x88 + slot), (-1, -1, -1), (-1, 0x99, -1)][impact] if impact else (-1, -1, -1)
                        for k in range(3):
                            w[LAYERS + 60 * slot + 20 * k] = lay[k] & 0xFFFFFFFF
                        w[IMPACT + 4 * slot], w[ITEM_E0 + 4 * slot], w[ITEM_C0 + 4 * slot] = [x & 0xFFFFFFFF for x in ih]
                        kids = []
                        if ready & 0xFF:
                            rel = VOICE_RELEASE if kind != 2 else SND_FREE
                            for i, hv in enumerate((h0, h1)):
                                if hv != -1:
                                    kids.append(D.kid(rel, [hv], 0))
                                    kids.append(D.kid(LAYER_INIT, [s + 4 + 20 * i], 0))
                            if hx != -1:
                                kids.append(D.kid(rel, [hx], 0))
                                kids.append(D.kid(LAYER_INIT, [s + 64], 0))
                            kids.append(D.kid(rel, [hw], 0))
                            kids.append(D.kid(LAYER_INIT, [WHEEL + 20 * slot], 0))
                            if kind == 2:
                                for k in range(3):
                                    kids.append(D.kid(SND_FREE, [lay[k]], 0))
                                    kids.append(D.kid(LAYER_INIT, [LAYERS + 60 * slot + 20 * k], 0))
                                kids.append(D.kid(SND_FREE, [ih[0]], 0))
                                kids.append(D.kid(SND_FREE, [ih[1]], 0))
                                kids.append(D.kid(SND_FREE, [ih[2]], 0))
                        out.append({'args': [c], 'words': w, 'kids': kids})
    return out
