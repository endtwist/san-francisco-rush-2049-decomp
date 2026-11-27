#!/usr/bin/env python3
"""tools/native/targeted/cov2b_musyx.py -- targeted cases for the MusyX API functions no recorded session calls (coverage lane 2b).

  cov2b_musyx.py --cases DIR --ref-tree REF/game --tree TREE/game [--build DIR] [--tmp DIR] [FUNCTION ...]

Each function's seeds come from the generator an earlier lane wrote for it (the table below names it); nothing new is stated here.
Three kinds of generator:
  spec   a seed_cases.py spec (TEMPLATE + seeds(D)): run with seed_cases.py --spec
  table  an entry of the TABLE of r2_u3_audio.py / r3_u3_audio.py (seeds(D) of the same shape): run through a wrapper spec
  gen    a seed-file generator (b1_cases.py / u5_cases.py GEN, b2_uncalled_cases.py all_cases()): the seed records are written to a
         file and made again by the reference with real callees (seed_cases.py --regen)
The reference writes every exit word, return value and call (seed_cases.py); the case files land in DIR/targeted/<ADDR>.dcc.
"""
import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dcc_lib as D  # noqa: E402

FNS = {
    # function: (address, kind, generator, entry)
    'dataGetKeymap': (0x80016EE0, 'gen', 'b1_cases', 'dataGetKeymap'),
    'dataGetLayer': (0x80016F80, 'gen', 'b1_cases', 'dataGetLayer'),
    'dataInsertKeymap': (0x80015720, 'spec', 'r5_dataInsertKeymap.py', None),
    'dataInsertLayer': (0x80015A0C, 'spec', 'r5_dataInsertLayer.py', None),
    'dataRemoveKeymap': (0x800158D8, 'spec', 'r5_dataRemoveKeymap.py', None),
    'dataRemoveLayer': (0x80015C0C, 'spec', 'r5_dataRemoveLayer.py', None),
    'hwFrq2Pitch': (0x80014D30, 'spec', 'r5_hwFrq2Pitch.py', None),
    'hwGetPos': (0x80014C18, 'spec', 'r5_hwGetPos.py', None),
    'hw_ai_halt': (0x80014D1C, 'spec', 's2x1_hw_ai_halt.py', None),
    'hw_stream_loop_pad': (0x80014C60, 'table', 'r2_u3_audio', 'hw_stream_loop_pad'),
    'inpTranslateExCtrl': (0x80021548, 'spec', 'r5_inpTranslateExCtrl.py', None),
    'macSetExternalKeyoff': (0x80021700, 'spec', 'r5_macSetExternalKeyoff.py', None),
    's3d_clamp_14bit': (0x8001CCC0, 'spec', 'r5_s3d_clamp_14bit.py', None),
    's3d_clamp_7bit': (0x8001CC9C, 'spec', 'r5_s3d_clamp_7bit.py', None),
    's3d_fx_params_set': (0x8001CCDC, 'table', 'r3_u3_audio', 's3d_fx_params_set'),
    'seqContinue': (0x80018FEC, 'spec', 'r5_seqContinue.py', None),
    'seqMute': (0x800190AC, 'gen', 'b2_uncalled_cases', 0x800190AC),
    'seqPause': (0x80018C2C, 'gen', 'b1_cases', 'seqPause'),
    'seqSpeed': (0x80018F20, 'gen', 'b2_uncalled_cases', 0x80018F20),
    'sndConvertTicks': (0x8001E940, 'spec', 'stageA_M/sndConvertTicks_spec.py', None),
    'sndSeqContinue': (0x8001906C, 'gen', 'b2_uncalled_cases', 0x8001906C),
    'sndSeqMute': (0x80019144, 'gen', 'b2_uncalled_cases', 0x80019144),
    'sndSeqSpeed': (0x80018FA4, 'gen', 'b2_uncalled_cases', 0x80018FA4),
    'snd_pool_find_keymap': (0x80014EBC, 'gen', 'b2_uncalled_cases', 0x80014EBC),
    'snd_pool_find_layer': (0x80014EE8, 'gen', 'b2_uncalled_cases', 0x80014EE8),
    'snd_pre_nmi': (0x800205E4, 'spec', 's2x1_snd_pre_nmi.py', None),
    'synthGetTicksPerSecond': (0x80019AA8, 'gen', 'b2_uncalled_cases', 0x80019AA8),
    'synthInitPortamento': (0x80019BE4, 'gen', 'b2_uncalled_cases', 0x80019BE4),
    'synth_input_select': (0x80023754, 'gen', 'u5_cases', 'synth_input_select'),
    'synth_layer_start': (0x80019F48, 'table', 'r3_u3_audio', 'synth_layer_start'),
    'synth_legato_retrigger': (0x80019C8C, 'gen', 'b1_cases', 'synth_legato_retrigger'),
    'synth_mcmd_vol_select': (0x80023818, 'gen', 'b1_cases', 'synth_mcmd_vol_select'),
}

WRAPPER = '''import sys
sys.path.insert(0, %r)
import %s as M
_a, _r, _f = M.TABLE[%r]
TEMPLATE = {'addr': _a, 'sym': %r, 'ret': _r, 'sp': M.SP}
seeds = _f
'''


def gen_records(mod, entry):
    """the seed records of an old-style generator"""
    import importlib
    m = importlib.import_module(mod)
    if hasattr(m, 'GEN'):
        addr, f = m.GEN[entry]
        recs = f()
    else:
        recs = m.all_cases()[entry][1]
    for i, s in enumerate(recs):
        s['seq'] = i
    return recs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('--tree', required=True)
    ap.add_argument('--build')
    ap.add_argument('--tmp')
    ap.add_argument('-t', default='30')
    ap.add_argument('fns', nargs='*')
    a = ap.parse_args()
    tmp = tempfile.mkdtemp(prefix='cov2b', dir=a.tmp)
    base = [sys.executable, os.path.join(HERE, 'seed_cases.py'), '-t', a.t, '--ref-tree', a.ref_tree, '--dc-tree', a.tree, '--tree', a.tree]
    if a.build:
        base += ['--build', a.build]
    if a.tmp:
        base += ['--tmp', a.tmp]
    for fn in a.fns or sorted(FNS):
        addr, kind, g, entry = FNS[fn]
        out = os.path.join(a.cases, 'targeted', '%08X.dcc' % addr)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if kind == 'spec':
            cmd = base + ['--cases', a.cases, '--fn', fn, '--spec', os.path.join(HERE, g)]
        elif kind == 'table':
            w = os.path.join(tmp, 'wrap_%s.py' % fn)
            open(w, 'w').write(WRAPPER % (HERE, g, entry, fn.encode()))
            cmd = base + ['--cases', a.cases, '--fn', fn, '--spec', w]
        else:
            sf = os.path.join(tmp, '%08X.dcc' % addr)
            D.write(sf, gen_records(g, entry))
            cmd = base + ['--regen', sf, '--out', out]
        r = subprocess.run(cmd, capture_output=True, text=True)
        log = os.path.join(tmp, fn + '.log')
        open(log, 'w').write(r.stdout + r.stderr)
        summ = [l for l in r.stdout.splitlines() if l.startswith('seed_cases')]
        print('%-24s %s rc=%d %s' % (fn, kind, r.returncode, summ[0] if summ else '(no summary: %s)' % log), flush=True)


if __name__ == '__main__':
    main()
