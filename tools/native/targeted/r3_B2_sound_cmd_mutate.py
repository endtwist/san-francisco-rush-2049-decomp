"""Mutation of the handlers of sound_cmd_thread through the test registration of r3_B2_sound_cmd.py.

`diffcheck --mutate` mutates the body of the one function it is given; here that is the loop body registered at 0x800992F8 in a scratch tree,
whose code is the opcode handlers of the file. dc.py's `body_span` is replaced by the span of all handler code of the file (from the loop body
musyx_sound_cmd_handle to the test registration make_trees appends), the run is otherwise the tool's own (executed lines from an llvm-cov build over the cases, `--per N` mutants, a mutant is
killed when a case fails). The result is archived under the real function's name and the sha256 of the real source:

  python3 tools/native/targeted/r3_B2_sound_cmd_mutate.py run  [diffcheck args: --state ... --tree SCRATCH --ref-tree REF --mutate --per 40 0x800992F8]
  python3 tools/native/targeted/r3_B2_sound_cmd_mutate.py archive MUTATION_JSON       (-> tools/port/data/mutation/wave2-musyx.json, sound_cmd_thread)
"""
import hashlib
import json
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
SRC = 'game/audio/sound_cmd_thread.c'
ARCH = os.path.join(ROOT, 'tools/port/data/mutation/wave2-musyx.json')


def run(args):
    sys.path.insert(0, os.path.join(ROOT, 'tools/native'))
    sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
    import dc

    def body_span_all(src, name):
        return src.index('void musyx_sound_cmd_handle(OSMesg msg)\n{'), src.index('static PPRet pp_thunk_snd_cmd_handle')

    dc.body_span = body_span_all
    sys.argv = ['dc.py'] + args
    dc.main()


def archive(path):
    res = json.load(open(path))['0x800992F8']
    res['src'] = SRC
    res['src_sha'] = hashlib.sha256(open(os.path.join(ROOT, SRC), 'rb').read()).hexdigest()
    res['via'] = 'native-diffcheck'
    d = json.load(open(ARCH))

    def put(o):
        if isinstance(o, dict):
            if 'sound_cmd_thread' in o:
                o['sound_cmd_thread'] = res
                return True
            return any(put(v) for v in o.values())
        if isinstance(o, list):
            return any(put(v) for v in o)
        return False

    assert put(d)
    json.dump(d, open(ARCH, 'w'), indent=2, sort_keys=True)
    open(ARCH, 'a').write('\n')


if __name__ == '__main__':
    if sys.argv[1] == 'run':
        run(sys.argv[2:])
    else:
        archive(sys.argv[2])
