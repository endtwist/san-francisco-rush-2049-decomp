# gen_cases_fe10_ptrec.py — cases of gamecore/frontend/fe10_ptrec.c (lane b13a, docs/095; batch 14, docs/104);
# exec'd by gen_cases_fe10.py with its globals (case, d, out).
# Base states: real emulator entry captures (dumps/b13a/emucap.py, cov10 sessions totals / options from power-on
# with pad input only), linked under unique names as $DUMPS/b104/ptrec/caps/<session>_f<ADDR>_<k>.bin.gz (+ .regs).
import os as _os, gzip as _gz, struct as _st
_DU = _os.environ.get('DUMPS') or _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '../../../dumps')
_RCD = _os.path.join(_DU, 'b104/ptrec/caps')


def _rcaps(addr):
    if not _os.path.isdir(_RCD):
        return []
    return sorted(f[:-7] for f in _os.listdir(_RCD) if f.endswith('.bin.gz') and ('_f%08X_' % addr) in f)


def _rregs(cap):
    r = {}
    for l in open(_os.path.join(_RCD, cap + '.regs')):
        k, v = l.split()
        r[k] = int(v, 16) & 0xFFFFFFFF
    return r


def rc(fn, cap, args=None, pokes=None, stubs=None, note=''):
    case(fn, 'fx:x', args=args, pokes=pokes, stubs=stubs, note=note or cap)
    out[-1] = out[-1].replace(d('fx:x'), '${DUMPS}/b104/ptrec/caps/%s.bin.gz' % cap, 1)


REC = dict(rec_screen=0x80394058, rec_setup=0x80393B3C, rec_input=0x8039338C, rec_leave=0x803932E4, rec_page=0x803931C0,
           rec_counts=0x803930B8, rec_rows=0x80393004, rec_kind=0x80392F28, rec_draw=0x803923B0, rec_rdraw=0x803915E8)
for _fn, _a in REC.items():
    for c in _rcaps(_a):
        rc(_fn, c, args=[_rregs(c).get('r4', 0)] if _fn == 'rec_page' else None)

# designed cases, one part file per function group (same helpers / globals):
#   _small: setup / leave / page / counts / rows / kind; _in: records input + screen handler; _dr: the two drawers
for _part in ('small', 'in', 'dr'):
    _pf = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), 'gen_cases_fe10_ptrec_%s.py' % _part)
    if _os.path.exists(_pf):
        exec(compile(open(_pf).read(), _pf, 'exec'))
