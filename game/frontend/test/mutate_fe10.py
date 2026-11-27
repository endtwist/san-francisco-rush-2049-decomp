#!/usr/bin/env python3
"""mutate_fe10.py [ORACLE] [CASES] [--file SRC.c] [--max N] [--jobs J]   (lane fe10, references/front-end-screens.md)

Copy of game/boot/test/mutate_boot.py; targets / functions per file from
the file's own "fe10-mutate" marker comment.

Mutation check of the boot lane's hand ports against oracle_boot (same
method as the race lane's game/race/test/mutate_hand.py, references/car-physics.md):
every mutant of SRC.c (one operator at one site, sites in the code body only,
comments and the #define block excluded) is compiled into a private
oracle_hand and run over CASES; killed = the oracle FAILs (or crashes /
times out). A mutant whose object code is identical to the original's is
EQUIVALENT and not counted. Prints the kill rate and every survivor.

Only the bodies of the functions that have an oracle_boot target are
mutated (FUNCS below); thread bodies, host endpoints and adapters are not
under the oracle. Exit 1 if any file kills < 80%.

Env: GC_BUILD_DIR (scratch, default /tmp/boot-build6-game), DUMPS."""
import argparse, concurrent.futures as cf, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
GC = os.path.abspath(os.path.join(HERE, "..", ".."))
BOOT = os.path.join(GC, "frontend")
# per source file: oracle targets and mutated function bodies, from a marker
# comment in the file itself:  /* fe10-mutate targets: a,b ; funcs: f,g,h */
TARGETS, FUNCS = {}, {}
for _f in sorted(os.listdir(BOOT)):
    if _f.startswith("fe10_") and _f.endswith(".c"):
        _m = re.search(r"fe10-mutate targets:\s*([\w,]+)\s*;\s*funcs:\s*([\w,]+)", open(os.path.join(BOOT, _f)).read())
        if _m:
            TARGETS[_f], FUNCS[_f] = _m.group(1), _m.group(2)
OPS = [
    (r"(?<![<>=!])==(?!=)", "!="), (r"!=", "=="), (r"(?<![<>])<(?![<=])", "<="), (r"<=", "<"),
    (r"(?<![<>-])>(?![>=])", ">="), (r">=", ">"), (r"&&", "||"), (r"\|\|", "&&"),
    (r"(?<=[\w)\]] )\+ (?=[\w(])", "- "), (r"(?<=[\w)\]] )- (?=[\w(])", "+ "),
    (r"(?<=[\w)\]] )\* (?=[\w(])", "+ "),
    (r"\b0x([0-9A-Fa-f]+)u?\b", None),        # constant +1
    (r"\b([1-9][0-9]*)(?![.\w])", None),       # decimal +1
    (r"\b10\.0f\b", "9.0f"),
]
CFLAGS = "-O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w".split()


def incs():
    return ["-I" + GC + "/runtime", "-I" + GC + "/core", "-I" + GC, "-I" + BOOT, "-I" + HERE]


def others(src):
    rt = GC + "/runtime/"
    # the link inputs of test_fe10.sh: every hand port except the adapter table, and the production ports a case can run as C
    hand = [os.path.join(BOOT, f) for f in sorted(os.listdir(BOOT)) if f.startswith("fe10_") and f.endswith(".c") and f != "fe10_adapters.c"]
    hand = [h for h in hand if os.path.abspath(h) != os.path.abspath(src)]
    psrcs = [os.path.join(GC, "physics", "scene_node_create_for_views.c"), os.path.join(GC, "math", "sign_extend_call.c")]
    return [HERE + "/oracle_fe10.c", HERE + "/fe10_stubs.c", rt + "pp_registry.c", rt + "test/pp_fallback_rom.c", rt + "test/mipsi.c",
            GC + "/core/core.c", GC + "/core/test/rdram_mirror.c", GC + "/core/os_shim.c"] + hand + psrcs


def mutants(lines):
    body = False
    for i, l in enumerate(lines):
        s = l.strip()
        if re.match(r"^(static |void |s32 |u32 |f32 |int )", l) and "(" in l and not s.endswith(";"):
            body = True
        if not body or s.startswith(("#", "/*", "*", "//")) or not s:
            continue
        # shadow-stack layout lines (PP_FRAME size, local out-slot offsets)
        # carry the marker /* frame */: the slots live in the scratch area,
        # which is not game memory, so moving them is not a behaviour
        # change. Such lines get no mutants.
        # shadow-stack mirroring (stores to the ROM frame slots, fp + N) and the
        # pp_call plumbing (the PPArg count after the label string) are not
        # game behaviour: no mutants there (as the race lane's /* frame */ lines)
        if "/* frame */" in l or "PP_FRAME" in l or re.match(r"^\s*pp_st_\w+\(fp \+", l):
            continue
        code = l.split("/*")[0].split("//")[0]
        for pat, rep in OPS:
            for m in re.finditer(pat, code):
                if rep is None and re.search(r'",\s*$', code[:m.start()]):
                    continue
                if rep is None:
                    g = m.group(1)
                    if pat.startswith(r"\b0x"):
                        new = "0x%X%s" % (int(g, 16) + 1, "u" if m.group(0).endswith("u") else "")
                    else:
                        new = str(int(g) + 1)
                else:
                    new = rep
                nl = code[:m.start()] + new + code[m.end():] + l[len(code):]
                if nl != l:
                    yield i, nl, "%s -> %s" % (m.group(0), new)
        if re.match(r"^\s*(pp_(st|call)_\w+|gc_w\w*)\(.*\);\s*$", code):
            yield i, re.sub(r"\S.*", "/* deleted */;", l, count=1), "delete statement"


def ranges(lines, funcs):
    """line index ranges [start, end) of each named top-level function body"""
    out = []
    for f in funcs:
        # batch 15: skip forward declarations (`T f(args);`), which used to be taken as the definition
        # (the range then covered the next function defined after the prototype, e.g. fe_pak_note_find -> sfx)
        st = next(i for i, l in enumerate(lines) if re.match(r"^\w[\w\s\*]*\b%s\(" % re.escape(f), l)
                  and not re.sub(r"/\*.*?\*/|//.*$", "", l).rstrip().endswith(";"))
        # brace depth (batch 12): a one-line helper `static T f(..) { ... }` used to extend to the
        # next column-0 "}", i.e. over the following functions
        depth, started, en = 0, False, None
        for i in range(st, len(lines)):
            code = re.sub(r"/\*.*?\*/|//.*$|'.'|\"(\\.|[^\"\\])*\"", "", lines[i])
            depth += code.count("{") - code.count("}")
            started = started or "{" in code
            if started and depth == 0:
                en = i + 1
                break
        if en is None:
            en = next(i for i in range(st + 1, len(lines)) if lines[i].startswith("}")) + 1
        out.append((st, en))
    return out


_OBJ_CACHE = {}


def other_objs(src, scratch):
    """the unchanged link inputs compiled once per run (batch 12: the per-mutant
    link used to recompile mipsi / core / the oracle from source every time)"""
    if src in _OBJ_CACHE:
        return _OBJ_CACHE[src]
    d = os.path.join(scratch, "objcache")
    os.makedirs(d, exist_ok=True)
    out = []
    for f in others(src):
        # batch 15 final lane F: the key also covers the test/*.inc files oracle_fe10.c includes (the
        # target table): a new target added to an .inc used to reuse a stale cached oracle object, so -f NEW ran no
        # line and every mutant "survived"
        incs_txt = "".join(open(os.path.join(HERE, x), "rb").read().hex() for x in sorted(os.listdir(HERE)) if x.endswith(".inc"))
        h = hashlib.sha1((open(f, "rb").read().hex() + incs_txt + " ".join(CFLAGS)).encode()).hexdigest()[:16]
        o = os.path.join(d, os.path.basename(f)[:-2] + "_" + h + ".o")
        if not os.path.exists(o):
            tmp = o + ".%d.tmp" % os.getpid()
            # test_fe10.sh compiles the oracle with the ipa map file path
            defs = ['-DFE10_IPA_MAPS="%s"' % os.path.join(GC, "tests", "oracle", "test", "ipa_maps.txt")] if os.path.basename(f) == "oracle_fe10.c" else []
            r = subprocess.run(["cc", "-c"] + CFLAGS + incs() + defs + [f, "-o", tmp], capture_output=True)
            if r.returncode:
                raise SystemExit("cannot compile %s:\n%s" % (f, r.stderr.decode()[-2000:]))
            os.replace(tmp, o)
        out.append(o)
    _OBJ_CACHE[src] = out
    return out


def build(src_text, srcname, tag, scratch):
    d = os.path.join(scratch, "mut", tag)
    os.makedirs(d, exist_ok=True)
    c = os.path.join(d, os.path.basename(srcname))
    open(c, "w").write(src_text)
    o = os.path.join(d, "m.o")
    r = subprocess.run(["cc", "-c"] + CFLAGS + incs() + [c, "-o", o], capture_output=True)
    if r.returncode:
        return None, None
    h = hashlib.sha1(open(o, "rb").read()).hexdigest()
    exe = os.path.join(d, "oracle")
    return o, (h, exe, c)


def run_file(src, cases, mx, jobs, scratch, funcs=None, targets=None, per=0, seed=7, tag=""):
    """funcs / targets (batch 12): mutate only these bodies and run only these oracle targets
    (a per-function measurement); per: deterministic random sample of that many mutants"""
    base = os.path.basename(src)
    funcs = funcs or FUNCS[base]
    targets = targets or TARGETS[base]
    lines = open(src).read().split("\n")
    _, (h0, _, _) = build("\n".join(lines), src, "orig_" + base, scratch)
    ms = list(mutants(lines))
    rs = ranges(lines, funcs.split(","))
    ms = [m for m in ms if any(s0 <= m[0] < e0 for s0, e0 in rs)][:mx]
    if per and len(ms) > per:
        import random
        random.Random(seed).shuffle(ms)
        ms = sorted(ms[:per])
    other_objs(src, scratch)
    tg = tag or base

    def one(k):
        i, nl, what = ms[k]
        t = list(lines); t[i] = nl
        o, info = build("\n".join(t), src, "%s_m%d" % (tg, k), scratch)
        if o is None:
            return k, "uncompilable", what
        h, exe, c = info
        if h == h0:
            return k, "equivalent", what
        r = subprocess.run(["cc", "-o", exe, o] + other_objs(src, scratch) + ["-lz", "-lm"], capture_output=True)
        if r.returncode:
            return k, "uncompilable", what
        try:
            r = subprocess.run([exe, cases, "-x", "-f", targets], capture_output=True, timeout=600)
            return k, "killed" if r.returncode else "survived", what
        except subprocess.TimeoutExpired:
            return k, "killed", what

    res = {}
    with cf.ThreadPoolExecutor(jobs) as ex:
        for k, v, what in ex.map(one, range(len(ms))):
            res[k] = v
            if v == "survived":
                print("SURVIVED %s line %d: %s   | %s" % (os.path.basename(src), ms[k][0] + 1, what, lines[ms[k][0]].strip()))
    killed = sum(v == "killed" for v in res.values())
    surv = sum(v == "survived" for v in res.values())
    eq = sum(v == "equivalent" for v in res.values())
    unc = sum(v == "uncompilable" for v in res.values())
    tot = killed + surv
    print("MUTATION %s%s: %d/%d killed = %.1f%% (%d equivalent, %d uncompilable, not counted)" %
          (base, (" [%s: %s]" % (targets, funcs)) if tag else "", killed, tot, 100.0 * killed / tot if tot else 100.0, eq, unc), flush=True)
    return tot == 0 or killed / tot >= 0.8


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("oracle", nargs="?"); ap.add_argument("cases", nargs="?", default=None)
    ap.add_argument("--file"); ap.add_argument("--max", type=int, default=3000)
    ap.add_argument("--jobs", type=int, default=min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))
    ap.add_argument("--funcs", help="per-function run: bodies to mutate (needs --file, --targets)")
    ap.add_argument("--targets", help="per-function run: oracle targets to run")
    ap.add_argument("--per", type=int, default=0, help="random sample of N mutants (seeded)")
    ap.add_argument("--seed", type=int, default=7)
    a = ap.parse_args()
    scratch = os.environ.get("GC_BUILD_DIR", "/tmp/fe10-build") + "/fe10-test"
    files = [a.file] if a.file else [os.path.join(BOOT, f) for f in FUNCS]
    ok = True
    for f in files:
        ok = run_file(f, a.cases, a.max, a.jobs, scratch, a.funcs, a.targets, a.per, a.seed,
                      (a.targets or "") if a.funcs else "") and ok
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
