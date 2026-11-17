#!/usr/bin/env python3
"""musyx_capture.py — capture.py for the musyx shard with ROM sizes for the wave-2 MusyX ports.

SUPERSEDED (batch 11): tools/port/fninfo.py now reads the same wave-2 port headers, so
tools/port/data/fninfo.tsv carries these sizes and plain capture.py arms the guided captures.
Kept for the rounds 3-4 command lines of docs/080; it adds nothing any more.

  musyx_capture.py [capture.py args]      (same arguments as tools/harvest/capture.py)

capture.py gives a function a guided capture (follow the activation to its return, record its
branch outcomes, save on a WANT outcome) only when tools/port/data/fninfo.tsv knows its ROM size.
fninfo.tsv covers the wave-1 images; 81 of the musyx shard's targets (the per-frame voice
engine 0x8001xxxx-0x80021xxx among them: func_80021150, func_80020A04, func_8001E688 ...) are
not in it, so they only ever got spread captures (boot / phase entries) and their rare branch
outcomes were never caught. Each wave-2 musyx port header (gen/ or overrides/) states the ROM range
("ROM addr 0x... size N", tools/port2/musyx/choose.py); this wrapper adds those sizes (fninfo
entries win) and runs capture.main() unchanged. No other behaviour differs. (docs/080 sec. 6)"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/harvest'))
import capture  # noqa: E402

_orig = capture.fninfo
HDR = re.compile(r'function\s*:\s*(\S+)\s+ROM addr\s+0x([0-9A-Fa-f]{8})\s+size\s+(\d+)')


def fninfo():
    out = _orig()
    added = 0
    for p in (glob.glob(os.path.join(ROOT, 'game/tests/oracle_musyx/overrides/*.c')) +
              glob.glob(os.path.join(ROOT, 'game/tests/oracle_musyx/gen/*.c'))):
        with open(p) as f:
            m = HDR.search(f.read(2048))
        if m and int(m.group(3)) > 0:
            k = '0x' + m.group(2).upper()
            if k not in out:
                out[k] = int(m.group(3))
                added += 1
    if not getattr(fninfo, 'said', False):
        print('musyx_capture: %d ROM sizes added from game/tests/oracle_musyx/{overrides,gen} headers' % added, flush=True)
        fninfo.said = True
    return out


capture.fninfo = fninfo

if __name__ == '__main__':
    capture.main()
