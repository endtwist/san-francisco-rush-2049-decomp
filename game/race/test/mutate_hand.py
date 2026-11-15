#!/usr/bin/env python3
"""mutate_hand.py SRC.c CASES [--target NAME] [--max N] [--jobs J] [--funcs F1,F2]

Mutation check of a racebattle hand port against oracle_hand (docs/064):
every mutant of SRC.c (one operator at one site, sites in the code body only,
comments and the #define block excluded) is compiled into a private
oracle_hand and run over CASES; killed = the oracle FAILs (or crashes /
times out). A mutant whose object code is identical to the original's is
EQUIVALENT and not counted. Prints the kill rate and every survivor.

--funcs restricts the mutation sites to the bodies of the named C functions
(race.c: only race_distance_update is under oracle_hand; docs/066 sec. 13).

Env: GC_BUILD_DIR (scratch, default /tmp/racebattle-build), DUMPS."""
import argparse, concurrent.futures as cf, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
GC = os.path.abspath(os.path.join(HERE, "..", ".."))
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
    # -I race/: race.c includes "race.h" by its own name (the mutant is compiled from a scratch copy)
    return ["-I" + GC + "/ported", "-I" + GC + "/ported/rt", "-I" + GC + "/core", "-I" + GC, "-I" + GC + "/race", "-I" + HERE]


def others(src):
    rt = GC + "/ported/rt/"
    # every race hand port with a Target row (docs/064, docs/066)
    hand = [GC + "/race/" + f for f in ("race.c", "sim_step.c", "branch.c", "replay.c", "respawn.c", "race_modes.c", "race_frame.c", "player_update.c", "race_init.c", "stunt_frame.c", "drone_catchup.c", "race_state.c", "race_countdown.c")]
    hand = [h for h in hand if os.path.exists(h) and os.path.abspath(h) != os.path.abspath(src)]
    return [HERE + "/oracle_hand.c", rt + "pp_registry.c", rt + "pp_fallback_rom.c", rt + "mipsi.c",
            GC + "/core/core.c", GC + "/core/os_shim.c"] + hand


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
        # change (docs/066 sec. 6). Such lines get no mutants.
        if "/* frame */" in l:
            continue
        code = l.split("/*")[0].split("//")[0]
        for pat, rep in OPS:
            for m in re.finditer(pat, code):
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
        st = next(i for i, l in enumerate(lines) if re.match(r"^\w[\w\s\*]*\b%s\(" % re.escape(f), l))
        en = next(i for i in range(st + 1, len(lines)) if lines[i].startswith("}")) + 1
        out.append((st, en))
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src"); ap.add_argument("cases")
    ap.add_argument("--target"); ap.add_argument("--max", type=int, default=400)
    ap.add_argument("--jobs", type=int, default=min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))
    ap.add_argument("--funcs", help="F1,F2 — only sites inside these function bodies")
    ap.add_argument("--range", help="A:B — only mutants A..B-1 (split a long run; sum the parts)")
    a = ap.parse_args()
    scratch = os.environ.get("GC_BUILD_DIR", "/tmp/racebattle-build")
    lines = open(a.src).read().split("\n")
    _, (h0, _, _) = build("\n".join(lines), a.src, "orig", scratch)
    ms = list(mutants(lines))
    if a.funcs:
        rs = ranges(lines, a.funcs.split(","))
        ms = [m for m in ms if any(s0 <= m[0] < e0 for s0, e0 in rs)]
    ms = ms[: a.max]
    lo, hi = 0, len(ms)
    if a.range:
        lo, hi = (int(x) for x in a.range.split(":"))

    def one(k):
        i, nl, what = ms[k]
        t = list(lines); t[i] = nl
        o, info = build("\n".join(t), a.src, "m%d" % k, scratch)
        if o is None:
            return k, "uncompilable", what
        h, exe, c = info
        if h == h0:
            return k, "equivalent", what
        r = subprocess.run(["cc", "-O2", "-o", exe, o] + CFLAGS[1:] + incs() + others(a.src) + ["-lz", "-lm"],
                           capture_output=True)
        if r.returncode:
            return k, "uncompilable", what
        cmd = [exe, a.cases, "-x"] + (["-f", a.target] if a.target else [])
        try:
            r = subprocess.run(cmd, capture_output=True, timeout=600)
            return k, "killed" if r.returncode else "survived", what
        except subprocess.TimeoutExpired:
            return k, "killed", what

    res = {}
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for k, v, what in ex.map(one, range(lo, min(hi, len(ms)))):
            res[k] = v
            if v == "survived":
                print("SURVIVED line %d: %s   | %s" % (ms[k][0] + 1, what, lines[ms[k][0]].strip()))
    killed = sum(v == "killed" for v in res.values())
    surv = sum(v == "survived" for v in res.values())
    eq = sum(v == "equivalent" for v in res.values())
    unc = sum(v == "uncompilable" for v in res.values())
    tot = killed + surv
    print("MUTATION %s: %d/%d killed = %.1f%% (%d equivalent, %d uncompilable, not counted)" %
          (os.path.basename(a.src), killed, tot, 100.0 * killed / tot if tot else 100.0, eq, unc))
    return 0 if tot and killed / tot >= 0.8 else 1


if __name__ == "__main__":
    sys.exit(main())
