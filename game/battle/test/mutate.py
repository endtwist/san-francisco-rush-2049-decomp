#!/usr/bin/env python3
"""game/battle/test/mutate.py — mutation kill rate for battle hand ports
( V3 criterion; references/battle-mode.md).

usage: mutate.py <c-function-name> <case-prefix> [--per N] [--seed S]
For every line of the function's body: operator mutants (relational flip,
==/!=, +/-, integer constant +1/-1, && <-> ||, statement deletion of a call or
store). A mutant whose object file is byte-identical to the original's is
EQUIVALENT and not counted. Otherwise the battle harness is rebuilt with the
mutant and run on the cases whose name starts with <case-prefix>; KILLED =
any FAIL / crash / timeout. Prints killed/total and the survivors."""
import os, re, subprocess, sys, tempfile, shutil, random, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, "src")
CC = os.environ.get("CC", "cc")
CFLAGS = "-std=c11 -O2 -w -ffp-contract=off -fno-strict-aliasing".split()

def find_fn(name):
    for f in sorted(os.listdir(SRC)):
        if not f.endswith(".c"): continue
        p = os.path.join(SRC, f); t = open(p).read().split("\n")
        for i, l in enumerate(t):
            if re.match(r"^[a-z0-9_ ]+\b%s\(" % re.escape(name), l) and not l.rstrip().endswith(";"):
                depth = 0; started = False
                for j in range(i, len(t)):
                    depth += t[j].count("{") - t[j].count("}")
                    if "{" in t[j]: started = True
                    if started and depth == 0:
                        if j == i:          # one-line body `T f(..) { ...; }`: mutate that line (fe12)
                            return p, i, i + 1
                        return p, i + 1, j
    sys.exit("function %s not found" % name)

OPS = [(r"<=", "<"), (r"(?<![<>=!])<(?![<=])", "<="), (r">=", ">"), (r"(?<![<>=\-])>(?![>=])", ">="),
       (r"==", "!="), (r"!=", "=="), (r"&&", "||"), (r"\|\|", "&&"),
       (r"(?<![+\-*/eE])\+(?![+=])", "-"), (r"(?<![\-eE>])-(?![-=>])", "+"), (r"\*(?!/)", "/")]

def mutants(lines, lo, hi):
    out = []
    for i in range(lo, hi):
        l = lines[i]
        code = l.split("/*")[0].split("//")[0]
        if not code.strip() or code.strip().startswith("#"): continue
        for pat, rep in OPS:
            for m in re.finditer(pat, code):
                out.append((i, l[:m.start()] + rep + l[m.end():], "%s->%s" % (m.group(0), rep)))
        for m in re.finditer(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(u?)(?![\w.])", code):
            v = int(m.group(1), 0)
            for nv in (v + 1, v - 1):
                if nv < 0: continue
                s = (hex(nv) if m.group(1).startswith("0x") else str(nv)) + m.group(2)
                out.append((i, l[:m.start()] + s + l[m.end():], "%s->%s" % (m.group(0), s)))
        st = code.strip()
        if st.endswith(";") and ("(" in st or "W" in st[:3]) and not st.startswith(("return", "if", "for", "while", "else", "}", "{", "s32", "u32", "f32", "static", "const")):
            ind = l[:len(l) - len(l.lstrip())]
            out.append((i, ind + ";", "delete"))
    return out

def obj_hash(path):
    o = path + ".o"
    r = subprocess.run([CC] + CFLAGS + ["-c", path, "-o", o], capture_output=True)
    if r.returncode: return None
    return hashlib.sha256(open(o, "rb").read()).hexdigest()

def main():
    a = sys.argv[1:]
    if len(a) < 2: sys.exit(__doc__)
    fn, prefix = a[0], a[1]
    per = int(a[a.index("--per") + 1]) if "--per" in a else 0
    seed = int(a[a.index("--seed") + 1]) if "--seed" in a else 1
    path, lo, hi = find_fn(fn)
    lines = open(path).read().split("\n")
    ms = mutants(lines, lo, hi)
    if per and len(ms) > per:
        random.Random(seed).shuffle(ms); ms = ms[:per]
    tmp = tempfile.mkdtemp(prefix="bxmut")
    shutil.copytree(ROOT, os.path.join(tmp, "battle"), ignore=shutil.ignore_patterns("fixtures"))
    os.symlink(os.path.join(ROOT, "fixtures"), os.path.join(tmp, "battle", "fixtures"))
    tb = os.path.join(tmp, "battle")
    tpath = os.path.join(tb, "src", os.path.basename(path))
    base = obj_hash(tpath)
    test_srcs = [os.path.join(tb, "test", x) for x in ("mipsi.c", "bx_ext_oracle.c", "harness.c", "cases.c", "cases2.c", "cases3.c", "cases4.c")]
    srcs = [os.path.join(tb, "src", x) for x in sorted(os.listdir(os.path.join(tb, "src"))) if x.endswith(".c") and x != "bx_ext_stub.c"]
    killed = total = equiv = 0; surv = []
    dumps = os.path.join(os.path.dirname(os.path.dirname(ROOT)), "dumps")
    for (i, newl, what) in ms:
        t = list(lines); t[i] = newl
        open(tpath, "w").write("\n".join(t))
        h = obj_hash(tpath)
        if h is None: continue          # does not compile: not a mutant
        if h == base: equiv += 1; continue
        exe = os.path.join(tmp, "h")
        r = subprocess.run([CC] + CFLAGS + ["-o", exe] + srcs + test_srcs + ["-lz", "-lm"], capture_output=True)
        if r.returncode: continue
        total += 1
        try:
            r = subprocess.run([exe, "-f", os.path.join(tb, "fixtures"), "-d", dumps, prefix], capture_output=True, text=True, timeout=300,
                               env=dict(os.environ, BX_NOCOV="1"))
            k = r.returncode != 0
        except subprocess.TimeoutExpired:
            k = True
        if k: killed += 1
        else: surv.append("  line %d %s: %s" % (i + 1, what, newl.strip()))
    open(tpath, "w").write("\n".join(lines))
    shutil.rmtree(tmp, ignore_errors=True)
    print("MUT %s cases=%s killed %d/%d = %.0f%% (equivalent %d)" % (fn, prefix, killed, total, 100.0 * killed / total if total else 100.0, equiv))
    for s in surv: print(s)

main()
