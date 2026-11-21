"""Seeds for pak_note_scan (0x800C813C), round 5 U3-pak-save: the 22 sessions only run the frame-counter prologue (no port is scanned), so every
branch of the scan is a seed: the wait counter (2, 3, 1, 0), the port flags (scanned, pak present and enabled, rumble pak), the port the
scan is already on, an empty note list, a note of another game, a ghost suffix (pak_ghost_entry_add), a note already in the entry list, a
note whose load leaves no image, the verify results (first fails and second passes, both fail, first passes), insertion before / after /
into an empty entry list, and a load that disables the pak under the loop. Entry only: the callee log is what the original calls in each
scenario (modelled here by control flow), the callees' effects are left empty (the function reads nothing a callee wrote but the words the
entry states); the reference records the result (seed_cases.py)."""
import struct

PAKS, SCAN_FLAGS, WAIT, CUR = 0x80144030, 0x80117434, 0x8011742C, 0x80117430
LISTS, HANDLES, NOTES = 0x80144D60, 0x80144C60, 0x80144DC0
HEAD, SLOTS, ENTRIES = 0x80152028, 0x8013F1F8, 0x8013F390
NEWSLOT = 0x8013F1F8 + 4 * 40        # the slot pak_entry_alloc hands out
POLL, STRNCMP, ENTRY_ADD, LOAD, ALLOC, MEMSET, VERIFY, MEMCPY, IMG_FREE, INSERT = 0x800A377C, 0x800950AC, 0x800C7EC8, 0x800A2990, 0x800C7200, 0x80002790, 0x800C7110, 0x80007C68, 0x800A25C0, 0x80091FBC


def fbits(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def seeds(D):
    out = []

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def scenario(wait=1, cur=-1, ports=None, existing=(), disable_after_load=False):
        """ports: four dicts {has, en, rum, flag, notes: [{name, ext, inlist, enabled, v0, v1, score}]}; existing: scores of entries already listed"""
        ports = ports or [{} for _ in range(4)]
        w = {}
        kids = [D.kid(POLL, [0, 0])]
        put(w, WAIT, wait & 0xFF, 1)
        put(w, CUR, cur & 0xFF, 1)
        # the existing entries: slots 0.., entries 0..; a note that is already listed gets an entry with its handle
        elist = [(s, None) for s in existing]
        n_idx = 0
        plans = []
        for p, pc in enumerate(ports):
            put(w, PAKS + 772 * p + 0, pc.get('has', 0), 1)
            put(w, PAKS + 772 * p + 1, pc.get('en', 0), 1)
            put(w, PAKS + 772 * p + 6, pc.get('rum', 0), 1)
            put(w, SCAN_FLAGS + p, pc.get('flag', 0), 1)
            notes = pc.get('notes', [])
            first = None
            prev_note = None
            for k, nt in enumerate(notes):
                ni = n_idx
                n_idx += 1
                h, n = HANDLES + 4 * ni, NOTES + 76 * ni
                put(w, h, n)
                if first is None:
                    first = h
                if prev_note is not None:
                    put(w, prev_note, h)
                prev_note = n
                put(w, n, 0)
                for i, ch in enumerate(b'RUSH2049' if nt.get('name', 0) else b'OTHERGAM'):
                    put(w, n + 18 + i, ch, 1)
                put(w, n + 53, 0x50 if nt.get('ext', 0) else 0x47, 1)
                hs, hdr = 0x80300100 + 0x100 * ni, 0x80310000 + 0x200 * ni
                put(w, n + 72, hs if nt.get('enabled', 1) else 0)
                put(w, hs, hdr)
                put(w, hdr + 6, nt.get('player', 3), 1)
                put(w, hdr + 7, nt.get('mode', 1), 1)
                for i in range(13):
                    put(w, hdr + 22 + i, 0x41 + i, 1)
                put(w, hdr + 40, 0x11223344 + ni)
                put(w, hdr + 44, 0x55667788 + ni)
                put(w, hdr + 56, fbits(nt.get('score', 10.0)))
                nt['_h'], nt['_n'] = h, n
                if nt.get('inlist'):
                    elist.append((nt.get('score', 10.0), h))
            put(w, LISTS + 16 * p + 8, first or 0)
            plans.append(pc)
        # the entry list: slot k -> entry k -> next slot
        for k, (sc, hnd) in enumerate(elist):
            put(w, SLOTS + 4 * k, ENTRIES + 44 * k)
            put(w, ENTRIES + 44 * k + 0, SLOTS + 4 * (k + 1) if k + 1 < len(elist) else 0)
            put(w, ENTRIES + 44 * k + 4, hnd or 0)
            put(w, ENTRIES + 44 * k + 32, fbits(sc))
        put(w, HEAD, SLOTS if elist else 0)
        put(w, NEWSLOT, ENTRIES + 44 * 40)
        # the callee log
        if wait >= 2:
            return {'args': [0, 0], 'words': w, 'kids': kids}
        c = cur
        flags = [pc.get('flag', 0) for pc in ports]
        pak_en = [pc.get('en', 0) for pc in ports]
        for p, pc in enumerate(ports):
            if not (wait != 0 or flags[p] or (pc.get('has', 0) and pak_en[p] and not pc.get('rum', 0))):
                continue
            if c == p:
                continue
            for nt in pc.get('notes', []):
                if not pak_en[p]:
                    break
                kids.append(D.kid(STRNCMP, [0x801211BC, nt['_n'] + 18, 8], 0 if nt.get('name', 0) else 1))
                if not nt.get('name', 0):
                    continue
                kids.append(D.kid(STRNCMP, [0x801211C8, nt['_n'] + 53, 1], 0 if nt.get('ext', 0) else 1))
                if nt.get('ext', 0):
                    kids.append(D.kid(ENTRY_ADD, [nt['_h']]))
                    continue
                if nt.get('inlist'):
                    continue
                chg = []
                if disable_after_load:
                    chg = [(PAKS + 772 * p, pc.get('has', 0) << 24)]
                    pak_en[p] = 0
                kids.append(D.kid(LOAD, [nt['_h'], 0, 88], 0, chg))
                if not nt.get('enabled', 1):
                    continue
                ent = ENTRIES + 44 * 40
                kids.append(D.kid(ALLOC, [], NEWSLOT))
                kids.append(D.kid(MEMSET, [ent, 0, 44], ent))
                kids.append(D.kid(VERIFY, [NEWSLOT, 0, 0], nt.get('v0', 0)))
                if nt.get('v0', 0) != 0:
                    kids.append(D.kid(VERIFY, [NEWSLOT, 1, 0], nt.get('v1', 0)))
                    if nt.get('v1', 0) == 0:
                        continue
                kids.append(D.kid(MEMCPY, [ent + 10, 0x80310000 + 0x200 * (n_of(nt)) + 22, 13], ent + 10))
                kids.append(D.kid(IMG_FREE, [nt['_h']]))
                before = 0
                for k, (sc, _) in enumerate(elist):
                    if nt.get('score', 10.0) < sc:
                        before = SLOTS + 4 * k
                        break
                kids.append(D.kid(INSERT, [0x80152020, NEWSLOT, before]))
            c = -1
        return {'args': [0, 0], 'words': w, 'kids': kids}

    def n_of(nt):
        return (nt['_n'] - NOTES) // 76

    ghost = {'name': 1}
    good = lambda **k: dict({'name': 1, 'enabled': 1}, **k)
    live = {'has': 1, 'en': 1}
    # the prologue
    for wait in (3, 2):
        out.append(scenario(wait=wait))
    # nothing to scan / port flags
    out.append(scenario(wait=1))
    out.append(scenario(wait=0, ports=[dict(live, rum=1), dict(has=1, en=0), dict(has=0, en=1), dict(flag=1)]))
    out.append(scenario(wait=1, ports=[dict(live), dict(live), dict(live), dict(live)]))
    out.append(scenario(wait=0, cur=2, ports=[dict(live, notes=[good()]), dict(live), dict(live, notes=[good()]), dict(live)]))
    # notes of another game, a ghost suffix, a note already listed
    out.append(scenario(wait=0, ports=[dict(live, notes=[{'name': 0}, {'name': 0}]), dict(), dict(), dict()]))
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(ext=1), good(ext=1)]), dict(), dict(), dict()]))
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(inlist=1, score=5.0), {'name': 0}]), dict(), dict(), dict()]))
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(inlist=1, score=5.0), good(score=7.0)]), dict(), dict(), dict()], existing=[1.0, 9.0]))
    # the add: no image, verify results, insertion position
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(enabled=0)]), dict(), dict(), dict()]))
    for v0, v1 in ((0, 0), (1, 0), (1, 1), (5, 0), (2, 3)):
        out.append(scenario(wait=0, ports=[dict(live, notes=[good(v0=v0, v1=v1)]), dict(), dict(), dict()]))
    for score in (0.5, 1.0, 4.0, 4.5, 20.0):
        out.append(scenario(wait=0, ports=[dict(live, notes=[good(score=score)]), dict(), dict(), dict()], existing=[1.0, 4.5, 9.0]))
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(score=3.0)]), dict(), dict(), dict()], existing=[]))
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(score=3.0)]), dict(live, notes=[good(score=2.0, ext=1), good(score=8.0, v0=1)]), dict(), dict(live, notes=[good(score=0.1)])], existing=[1.0, 4.5]))
    # a load that disables the pak
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(), good()]), dict(), dict(), dict()], disable_after_load=True))
    # the float score comparison at an equal time
    out.append(scenario(wait=0, ports=[dict(live, notes=[good(score=4.5)]), dict(), dict(), dict()], existing=[4.5]))
    return out

