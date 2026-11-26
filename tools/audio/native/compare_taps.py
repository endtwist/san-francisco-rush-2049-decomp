#!/usr/bin/env python3
"""tools/audio/native/compare_taps.py NATIVE.bin REFERENCE.bin [NAME] -- the audio tasks of one session played by the native build against
the same session played by the reference build (task files of the audio tap, audio_tap.h).

Tasks are paired by their number (both runs start at power-on and play the same script). Per pair: the task's field, its SFD count and
every SFD block, compared on the bytes the mixer reads (compare_sfd.live: SFD header and the voice records it counts, the fields an engine
leaves unwritten on a path masked); then the sample bytes the voice records name. Prints the totals and the first differing task, with
the first differing byte. Exit 0 only when both runs made the same number of tasks and every task is identical."""
import os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '../rec'))
from tasks import read_tasks
from compare_sfd import live

SFD = 0xA10


def sfds(t):
    return [t['pre'][t['data_ptr'] + s * SFD] for s in range(t['data_size'])]


def first_diff(a, b):
    for i in range(min(len(a), len(b))):
        if a[i] != b[i]:
            return i
    return min(len(a), len(b))


def main():
    nat = list(read_tasks(sys.argv[1]))
    ref = list(read_tasks(sys.argv[2]))
    name = sys.argv[3] if len(sys.argv) > 3 else os.path.basename(sys.argv[1])
    same = sfd_diff = smp_diff = 0
    first = None
    for tn, tr in zip(nat, ref):
        why = None
        if tn['song'] != tr['song']:
            why = 'field %d vs %d' % (tn['song'], tr['song'])
        elif tn['data_size'] != tr['data_size']:
            why = 'SFD count %d vs %d' % (tn['data_size'], tr['data_size'])
        else:
            for s, (a, b) in enumerate(zip(sfds(tn), sfds(tr))):
                la, lb = bytearray(live(a)), bytearray(live(b))
                for x in (la, lb):          # the loop marker (+0xC): the reference's is an address, the native one a flag
                    x[0xC:0x10] = (b'\0\0\0\1' if any(x[0xC:0x10]) else bytes(4))
                if la != lb:
                    o = first_diff(la, lb)
                    why = 'SFD %d byte 0x%X: %s vs %s' % (s, o, la[o:o + 4].hex(), lb[o:o + 4].hex())
                    break
        if why is None:
            blocks = {t['data_ptr'] + s * SFD for t in (tn, tr) for s in range(t['data_size'])}   # each run's own SFD place
            for k in sorted(set(tn['pre']) | set(tr['pre'])):
                if k in blocks or k == 0:   # address 0: a piece of a voice record that names no sample (the first RDRAM bytes are no sample data)
                    continue
                if tn['pre'].get(k) != tr['pre'].get(k):
                    why = 'sample bytes at 0x%08X differ' % k
                    smp_diff += 1
                    break
        elif why.startswith('SFD'):
            sfd_diff += 1
        if why is None:
            same += 1
        elif first is None:
            first = 'task %d (field %d): %s' % (tn['no'], tn['song'], why)
    n = min(len(nat), len(ref))
    ok = same == n and len(nat) == len(ref)
    print('%-14s tasks native %d reference %d; identical %d of %d; SFD differ %d, sample bytes differ %d%s -> %s' % (
        name, len(nat), len(ref), same, n, sfd_diff, smp_diff, ('; first: ' + first) if first else '', 'EQUAL' if ok else 'DIFF'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
