#!/usr/bin/env python3
"""r4_B2_add_in_words.py CASES SPEC -- put the callee-read words a seed spec declares back into the records the reference wrote.

seed_cases.py has the reference (the unconverted port) run each seed and keeps the record the reference wrote; a callee answered from the log is not
run there, so the record's calls carry no words-read (`in`) and the harness cannot check what the converted function leaves in the frame for it. A spec
that declares `kid['in']` (the words a callee would read: for object_box_car_collide the corner in the box frame and the offsets handed to
car_object_collide) gets them restored here, matched to the reference's records by their order and callee addresses. Run the unconverted tree on the
result first (`diffcheck --cases CASES --tree REF FUNCTION`, no --state): it enforces the words, so a declared value the original does not leave there
makes it fail.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dcc_lib as D  # noqa: E402


def main():
    cases, spec = sys.argv[1], sys.argv[2]
    s = importlib.util.spec_from_file_location('seed_spec', spec)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    seeds = m.seeds(D)
    path = os.path.join(cases, 'targeted', '%08X.dcc' % m.TEMPLATE['addr'])
    recs = D.read(path)
    by_key = {}
    for x in seeds:
        key = (tuple(a & 0xFFFFFFFF for a in x['args']), tuple(k['addr'] for k in x['kids']), tuple(tuple(a[1] for a in k['args']) for k in x['kids']))
        by_key.setdefault(key, []).append(x)
    done = miss = 0
    for r in recs:
        key = (tuple(a[1] for a in r['args']), tuple(k['addr'] for k in r['kids']), tuple(tuple(a[1] for a in k['args']) for k in r['kids']))
        # seeds that share the arguments, the words and the call shape differ only in the answers: take the one whose answers equal the record's
        cand = by_key.get(key, [])
        pick = None
        entry = {w[0]: w[1] for w in r['w']}
        for x in cand:
            if any(a & 0x1FFFFFFF in entry and entry[a & 0x1FFFFFFF] != v for a, v in x['words'].items()):
                continue
            # the reference lists a word a callee wrote with the value it already held under `in`: its changes plus its reads are the seed's changes
            if all(set(k['chg']) == set(k2['chg']) | set(k2['in']) for k, k2 in zip(x['kids'], r['kids'])):
                pick = x
                break
        if pick is None:
            miss += 1
            continue
        for k, k2 in zip(pick['kids'], r['kids']):
            have = set(k2['in'])
            k2['in'] = list(k2['in']) + [w for w in k['in'] if w not in have]
        done += 1
    D.write(path, recs)
    print('%d records, %d got their words-read, %d not matched' % (len(recs), done, miss))


if __name__ == '__main__':
    main()
