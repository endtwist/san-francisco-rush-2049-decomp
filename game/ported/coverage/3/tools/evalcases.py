#!/usr/bin/env python3
"""evalcases.py — evaluate candidate oracle case lines ONE AT A TIME with the
coverage oracle (oracle3cov) and return, per case: differential pass/fail/
invalid counts and the set of lines of the function's generated C (whole file
from the first ported body to the thunk: the function plus its embedded
same-file callee copies) that the case's CAND runs executed.

Library (used by choose.py / fuzzdirect.py):
    evaluate([(name, case_line), ...], jobs) -> [result dict, ...]
"""
import concurrent.futures, json, os, re, shutil, subprocess, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
B = os.environ.get('COV3_BUILD', '/tmp/m64-cov3/build/ported')
os.makedirs('/tmp/m64-cov3/eval', exist_ok=True)
WORK = os.environ.get('COV3_WORK') or tempfile.mkdtemp(prefix='w', dir='/tmp/m64-cov3/eval')
LLVM_COV = subprocess.run(['xcrun', '-f', 'llvm-cov'], capture_output=True, text=True).stdout.strip()
PROFDATA = subprocess.run(['xcrun', '-f', 'llvm-profdata'], capture_output=True, text=True).stdout.strip()
MAN = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
_RANGE = {}


def code_range(name):
    """(path, first line, last line) of the function's ported code in its file."""
    if name not in _RANGE:
        rec = MAN[name]
        path = os.path.realpath(os.path.join(P, rec['override_file'] if rec.get('override') else rec['file']))
        src = open(path).read()
        i = src.find('mechanically ported')
        i = src.rfind('\n', 0, i) + 1 if i >= 0 else src.find(' pp_%s(' % name)
        j = src.find('\nPPRet pp_thunk_%s' % name)
        _RANGE[name] = (path, src[:i].count('\n') + 1, src[:j].count('\n') + 1)
    return _RANGE[name]


def body_range(name):
    """lines of pp_NAME itself (excluding embedded static callee copies)."""
    path, lo, hi = code_range(name)
    src = open(path).read()
    i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
    return src[:i].count('\n') + 1, hi


def sig(name):
    path = code_range(name)[0]
    m = re.search(r'pp_info_%s = \{ "[^"]*", 0x([0-9A-Fa-f]+)u, "([^"]*)", \'(.)\'' % re.escape(name), open(path).read())
    return int(m.group(1), 16), m.group(2), m.group(3)


def _one(item):
    k, name, line = item
    d = os.path.join(WORK, 'c%06d' % k)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    cf = os.path.join(d, 'case.txt')
    open(cf, 'w').write(line + '\n')
    env = dict(os.environ, ROOT=os.environ.get('ROOT', ROOT), LLVM_PROFILE_FILE=os.path.join(d, 'p.profraw'))
    try:
        r = subprocess.run([os.path.join(B, 'oracle3cov'), cf, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-A', os.path.join(P, 'coverage/3/capture_maps.txt'),
                            '-f', name, '-v', '-S'], capture_output=True, text=True, env=env, timeout=600)
        out = r.stdout
    except subprocess.TimeoutExpired:
        out = 'TIMEOUT'
    res = {'name': name, 'case': line,
           'pass': len(re.findall(r'^  PASS ', out, re.M)), 'fail': len(re.findall(r'^  FAIL ', out, re.M)),
           'invalid': len(re.findall(r'^  INVALID ', out, re.M)), 'lines': [], 'first_fail': ''}
    m = re.search(r'^  FAIL .*$', out, re.M)
    if m:
        res['first_fail'] = m.group(0).strip()[:300]
    if res['pass'] + res['fail'] and os.path.exists(os.path.join(d, 'p.profraw')):
        prof = os.path.join(d, 'p.profdata')
        subprocess.run([PROFDATA, 'merge', '-sparse', '-o', prof, os.path.join(d, 'p.profraw')], capture_output=True)
        path, lo, hi = code_range(name)
        lc = subprocess.run([LLVM_COV, 'export', '-format=lcov', '-instr-profile', prof,
                             os.path.join(B, 'oracle3cov'), path], capture_output=True, text=True).stdout
        cur = None
        for l in lc.splitlines():
            if l.startswith('SF:'):
                cur = os.path.realpath(l[3:])
            elif l.startswith('DA:') and cur == path:
                ln, cnt = l[3:].split(',')[:2]
                if lo <= int(ln) <= hi and int(cnt) > 0:
                    res['lines'].append(int(ln))
    shutil.rmtree(d, ignore_errors=True)
    return res


def evaluate(items, jobs=None):
    os.makedirs(WORK, exist_ok=True)
    jobs = jobs or os.cpu_count() or 4
    work = [(k, n, l) for k, (n, l) in enumerate(items)]
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        return list(ex.map(_one, work))
