#!/usr/bin/env python3
"""tools/native/targeted/inject_in.py -- add the words a callee reads to the callee calls of the seeds seed_cases.py recorded.

  inject_in.py --cases DIR --fn ADDR --spec SPEC.py

seed_cases.py keeps what the reference wrote, and the reference does not run the callees (the declared log answers them), so a seed has no `in` words: the
bytes a text callee draws from a frame buffer go unchecked. SPEC.py may define

    def ins(D):  a list, one entry per seed (the order of seeds()): {kid_index: [(address, value), ...]}

the words that callee reads at that call. They are the author's statement about the original (the upper-cased text it draws); the identity run of the
reference (`diffcheck --cases DIR --tree REFTREE FUNCTION`, no --state) has to pass them before they are used against native code, and it checks them against
the words the unconverted port really leaves in its frame.
"""
import argparse
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dcc_lib as D  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--fn', required=True)
    ap.add_argument('--spec', required=True)
    a = ap.parse_args()
    s = importlib.util.spec_from_file_location('seed_spec', a.spec)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    addr = int(a.fn, 0)
    path = os.path.join(a.cases, 'targeted', '%08X.dcc' % addr)
    got = D.read(path)
    ins = m.ins(D)
    if len(ins) != len(got):
        sys.exit('inject_in: %d seeds in the spec, %d recorded: the reference dropped a seed (fix the spec first)' % (len(ins), len(got)))
    n = 0
    for c, spec_ins in zip(got, ins):
        for k, words in spec_ins.items():
            c['kids'][k]['in'] = [(w & 0x1FFFFFFF, v & 0xFFFFFFFF) for w, v in words]
            n += 1
    D.write(path, got)
    print('inject_in: 0x%08X: %d callee calls of %d seeds got their read words' % (addr, n, len(got)))


if __name__ == '__main__':
    main()
