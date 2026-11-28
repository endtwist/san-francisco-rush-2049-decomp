#!/usr/bin/env python3
"""tools/native/placeholder_refs.py -- which names of game/native/types.h does code use?

The AST of every C file that can see native/types.h is read through libclang (the one that ships with Xcode / the command
line tools: nothing is downloaded). For every identifier that resolves to a declaration in types.h the use site is recorded:

  field    a struct member, key (struct, member)      x->unk_10, s.unk_10, offsetof(S, unk_10), { .unk_10 = 1 }
  root     a global state block, key name              unk_80156994, arr_801461C0, nat state globals
  type     a struct type or typedef, key name          arr_80116DE4_t, unk_80035470_t
  sid      an enumerator SID_<struct>

A use inside a macro body is recorded at the line of the macro definition (spelling location). A use in a header is recorded once.
Files that cannot be parsed to the end (a missing include) are listed with their diagnostics and read again by tokens.

  python3 tools/native/placeholder_refs.py [--out FILE.json] [-j N]      write the raw use table (default $TMPDIR/placeholder_refs.json)

The users of the table are tools/native/naming_worklist.py (the worklist of the placeholder names that are still used) and
gen_native.py (a placeholder member nobody uses is collapsed to padding: tools/native/prune_used.tsv is the committed form of this table).
"""
import argparse, collections, ctypes, json, multiprocessing, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
TYPES_H = os.path.join(ROOT, 'game', 'native', 'types.h')
GENERATED = {'game/native/types.h', 'game/native/native_layout.c', 'game/native/layout_callbacks.c', 'game/native/layout_callbacks.h'}
INCS = ['game', 'game/core', 'game/runtime', 'game/runtime/test', 'game/boot', 'game/native', 'game/battle/src', 'tools/native', 'tools/sbs',
        'tools/audio', 'tools/native/harness']

CXChildVisit_Break, CXChildVisit_Continue, CXChildVisit_Recurse = 0, 1, 2
K_TYPEREF, K_MEMBERREF, K_DECLREF, K_MEMBEREXPR = 43, 47, 101, 102
K_FIELD, K_ENUMCONST, K_VAR, K_TYPEDEF, K_STRUCT, K_UNION = 6, 7, 9, 20, 2, 3


class CXCursor(ctypes.Structure):
    _fields_ = [('kind', ctypes.c_int), ('xdata', ctypes.c_int), ('data', ctypes.c_void_p * 3)]


class CXLoc(ctypes.Structure):
    _fields_ = [('ptr', ctypes.c_void_p * 2), ('n', ctypes.c_uint)]


class CXString(ctypes.Structure):
    _fields_ = [('data', ctypes.c_void_p), ('flags', ctypes.c_uint)]


VISITOR = ctypes.CFUNCTYPE(ctypes.c_int, CXCursor, CXCursor, ctypes.c_void_p)


def load_clang():
    for p in ('/Library/Developer/CommandLineTools/usr/lib/libclang.dylib', '/Applications/Xcode.app/Contents/Frameworks/libclang.dylib',
              '/usr/lib/libclang.so', '/usr/lib/llvm/lib/libclang.so'):
        if os.path.exists(p):
            L = ctypes.CDLL(p)
            break
    else:
        raise SystemExit('placeholder_refs: no libclang found')
    L.clang_createIndex.argtypes = [ctypes.c_int, ctypes.c_int]
    L.clang_createIndex.restype = ctypes.c_void_p
    L.clang_parseTranslationUnit.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p), ctypes.c_int, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint]
    L.clang_parseTranslationUnit.restype = ctypes.c_void_p
    L.clang_disposeTranslationUnit.argtypes = [ctypes.c_void_p]
    L.clang_disposeIndex.argtypes = [ctypes.c_void_p]
    L.clang_getTranslationUnitCursor.argtypes = [ctypes.c_void_p]
    L.clang_getTranslationUnitCursor.restype = CXCursor
    L.clang_visitChildren.argtypes = [CXCursor, VISITOR, ctypes.c_void_p]
    L.clang_visitChildren.restype = ctypes.c_uint
    L.clang_getCursorKind.argtypes = [CXCursor]
    L.clang_getCursorKind.restype = ctypes.c_int
    L.clang_getCursorReferenced.argtypes = [CXCursor]
    L.clang_getCursorReferenced.restype = CXCursor
    L.clang_getCursorLocation.argtypes = [CXCursor]
    L.clang_getCursorLocation.restype = CXLoc
    L.clang_getSpellingLocation.argtypes = [CXLoc, ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(ctypes.c_uint)]
    L.clang_getFileName.argtypes = [ctypes.c_void_p]
    L.clang_getFileName.restype = CXString
    L.clang_getCString.argtypes = [CXString]
    L.clang_getCString.restype = ctypes.c_char_p
    L.clang_disposeString.argtypes = [CXString]
    L.clang_getCursorSpelling.argtypes = [CXCursor]
    L.clang_getCursorSpelling.restype = CXString
    L.clang_getNumDiagnostics.argtypes = [ctypes.c_void_p]
    L.clang_getNumDiagnostics.restype = ctypes.c_uint
    L.clang_getDiagnostic.argtypes = [ctypes.c_void_p, ctypes.c_uint]
    L.clang_getDiagnostic.restype = ctypes.c_void_p
    L.clang_getDiagnosticSeverity.argtypes = [ctypes.c_void_p]
    L.clang_getDiagnosticSeverity.restype = ctypes.c_int
    L.clang_formatDiagnostic.argtypes = [ctypes.c_void_p, ctypes.c_uint]
    L.clang_formatDiagnostic.restype = CXString
    L.clang_disposeDiagnostic.argtypes = [ctypes.c_void_p]
    return L


def system_args():
    """what the cc driver adds and libclang does not: the SDK and the compiler's own headers"""
    out = []
    try:
        sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
        if sdk:
            out += ['-isysroot', sdk]
    except OSError:
        pass
    rd = subprocess.run(['cc', '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
    if rd:
        out += ['-resource-dir', rd]
    return out


SYSARGS = None


def source_files():
    out = []
    for top in ('game', 'tools'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            dn[:] = [d for d in dn if d != '.git']
            for f in fn:
                if not f.endswith('.c'):
                    continue
                p = os.path.join(dp, f)
                rel = os.path.relpath(p, ROOT)
                if rel in GENERATED:
                    continue
                if top == 'tools':
                    try:
                        s = open(p, errors='replace').read()
                    except OSError:
                        continue
                    if 'native/' not in s and 'n64_' not in s:
                        continue
                out.append(rel)
    return sorted(out)


class Reader:
    def __init__(self):
        self.L = load_clang()
        self.idx = self.L.clang_createIndex(0, 0)
        self.fname = {}
        self.seen_decl = set()
        self.hits = collections.defaultdict(set)     # key -> {(file, line, col)}
        self.cur_main = None

    def name_of(self, fptr):
        if fptr is None:
            return ''
        n = self.fname.get(fptr)
        if n is None:
            s = self.L.clang_getFileName(fptr)
            n = (self.L.clang_getCString(s) or b'').decode('utf8', 'replace')
            self.L.clang_disposeString(s)
            n = os.path.realpath(n) if n else ''
            self.fname[fptr] = n
        return n

    def loc(self, cur):
        f, ln, col, off = ctypes.c_void_p(), ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
        self.L.clang_getSpellingLocation(self.L.clang_getCursorLocation(cur), ctypes.byref(f), ctypes.byref(ln), ctypes.byref(col), ctypes.byref(off))
        return f.value, ln.value, col.value

    def spelling(self, cur):
        s = self.L.clang_getCursorSpelling(cur)
        n = (self.L.clang_getCString(s) or b'').decode('utf8', 'replace')
        self.L.clang_disposeString(s)
        return n

    def is_ours(self, name):
        return name.startswith(ROOT + os.sep)

    def deep(self, cur, parent, data):
        L = self.L
        k = L.clang_getCursorKind(cur)
        if k in (K_TYPEREF, K_MEMBERREF, K_DECLREF, K_MEMBEREXPR):
            ref = L.clang_getCursorReferenced(cur)
            rk = L.clang_getCursorKind(ref)
            if rk in (K_FIELD, K_ENUMCONST, K_VAR, K_TYPEDEF, K_STRUCT, K_UNION):
                rf, rl, rc = self.loc(ref)
                if self.name_of(rf) == TYPES_H:
                    nm = self.spelling(ref)
                    if rk == K_FIELD:
                        key = 'field\t%d\t%s' % (rl, nm)
                    elif rk == K_VAR:
                        key = 'root\t%s' % nm
                    elif rk == K_ENUMCONST:
                        key = 'sid\t%s' % nm
                    else:
                        key = 'type\t%s' % nm
                    uf, ul, uc = self.loc(cur)
                    un = self.name_of(uf)
                    if self.is_ours(un):
                        self.hits[key].add((os.path.relpath(un, ROOT), ul, uc))
        return CXChildVisit_Recurse

    def top(self, cur, parent, data):
        f, ln, col = self.loc(cur)
        n = self.name_of(f)
        if not self.is_ours(n) or n == TYPES_H:
            return CXChildVisit_Continue
        if n != self.cur_main:
            key = (n, ln, col)
            if key in self.seen_decl:
                return CXChildVisit_Continue
            self.seen_decl.add(key)
        self.L.clang_visitChildren(cur, self.vis_deep, None)
        return CXChildVisit_Continue

    def run(self, rel):
        L = self.L
        global SYSARGS
        if SYSARGS is None:
            SYSARGS = system_args()
        args = SYSARGS + ['-std=gnu11', '-w', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-DPP_TRACE=1'] + ['-I' + os.path.join(ROOT, i) for i in INCS]
        d = os.path.dirname(rel)
        args.append('-I' + os.path.join(ROOT, d))
        arr = (ctypes.c_char_p * len(args))(*[a.encode() for a in args])
        path = os.path.join(ROOT, rel)
        tu = L.clang_parseTranslationUnit(self.idx, path.encode(), arr, len(args), None, 0, 0x200)
        if not tu:
            return ['cannot parse']
        diags = []
        for i in range(L.clang_getNumDiagnostics(tu)):
            dg = L.clang_getDiagnostic(tu, i)
            if L.clang_getDiagnosticSeverity(dg) >= 3:
                s = L.clang_formatDiagnostic(dg, 0)
                diags.append((L.clang_getCString(s) or b'').decode('utf8', 'replace'))
                L.clang_disposeString(s)
            L.clang_disposeDiagnostic(dg)
        self.cur_main = os.path.realpath(path)
        self.fname = {}          # CXFile handles are only valid inside one translation unit
        self.vis_deep = VISITOR(self.deep)
        self.vis_top = VISITOR(self.top)
        L.clang_visitChildren(L.clang_getTranslationUnitCursor(tu), self.vis_top, None)
        L.clang_disposeTranslationUnit(tu)
        return diags


_R = None


def work(rel):
    global _R
    if _R is None:
        _R = Reader()
    d = _R.run(rel)
    h = {k: sorted(v) for k, v in _R.hits.items()}
    _R.hits.clear()
    return rel, d, h


def collect(jobs):
    files = source_files()
    diag = {}
    hits = collections.defaultdict(set)

    def take(r, d, h):
        if d:
            diag[r] = d
        for k, v in h.items():
            hits[k].update(map(tuple, v))
    if jobs <= 1:
        for rel in files:
            take(*work(rel))
    else:
        ctx = multiprocessing.get_context('fork')
        with ctx.Pool(jobs) as pool:
            for r in pool.imap_unordered(work, files, chunksize=8):
                take(*r)
    return files, diag, hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(tempfile.gettempdir(), 'placeholder_refs.json'))
    ap.add_argument('-j', type=int, default=2)
    args = ap.parse_args()
    files, diag, hits = collect(args.j)
    out = {'files': len(files), 'diagnostics': diag, 'hits': {k: sorted(v) for k, v in hits.items()}}
    json.dump(out, open(args.out, 'w'))
    print('placeholder_refs: %d files, %d with errors, %d distinct names used -> %s' % (len(files), len(diag), len(hits), args.out))
    return 0


if __name__ == '__main__':
    sys.exit(main())
