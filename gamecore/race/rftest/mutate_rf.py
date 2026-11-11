#!/usr/bin/env python3
"""mutate_rf.py CASES [--only t1,t2] [--per N] [--jobs J]

Mutation check of the raceframe hand ports (docs/082): an adapted copy of
gamecore/crash/test/mutate_crash.py (docs/078, method of docs/064 / docs/059 sec. 4):
for each target, mutants = one operator at one site of the bodies of the target's own
functions (TARGETS: source file + the C functions that implement it), at
most --per (default 16) per function, stratified over the whole body (evenly spaced lines
first; --per 100000 runs every site); identical
object code = EQUIVALENT (not counted); else linked into a private oracle_rf and run
over that target's case lines (-f, -x). Killed = FAIL / crash / timeout. Exit 1 if any
target is below 80 %. Env: GC_BUILD_DIR, DUMPS."""
import argparse, concurrent.futures as cf, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RACE = os.path.abspath(os.path.join(HERE, '..'))
GC = os.path.abspath(os.path.join(RACE, '..'))
TARGETS = {
    # 0x800C0AC0 / 0x800C04CC / 0x800C00E0: the registered port frontend/fe10_attract.c (batch 11)
    'anim': ('frontend/fe10_attract.c', ['fe_attract_anim', 'colour', 'turn', 'att_ctrl', 'att_sound', 'att_keys']),
    'pos': ('frontend/fe10_attract.c', ['att_pos']),
    'orient': ('frontend/fe10_attract.c', ['att_rot']),
    'layers': ('race/rf_sound.c', ['rf_car_surface_layers', 'surf_x', 'nth_div', 'layer_stop']),
    'layer': ('race/rf_sound.c', ['rf_layer_update']),
    'quad': ('race/rf_quad.c', ['rf_car_quad', 'quad_draw']),
}


def func_lines(lines, funcs):
    """line indices inside the bodies of the named functions"""
    keep = set()
    for i, l in enumerate(lines):
        m = re.match(r"^(?:static )?(?:inline )?\w+ \*?(\w+)\(", l)
        if m and m.group(1) in funcs and not l.rstrip().endswith(";"):
            j = i
            while j < len(lines) and lines[j].rstrip() != "}" and not (j > i and lines[j].startswith("static ")):
                keep.add(j); j += 1
            if j < len(lines) and lines[j].rstrip() == "}":
                keep.add(j)
            if l.rstrip().endswith("}"):
                keep.add(i)
    return keep
OPS = [
    (r"(?<![<>=!])==(?!=)", "!="), (r"!=", "=="), (r"(?<![<>-])<(?![<=])", "<="), (r"<=", "<"),
    (r"(?<![<>-])>(?![>=])", ">="), (r">=", ">"), (r"&&", "||"), (r"\|\|", "&&"),
    (r"(?<=[\w)\]] )\+ (?=[\w(])", "- "), (r"(?<=[\w)\]] )- (?=[\w(])", "+ "),
    (r"(?<=[\w)\]] )\* (?=[\w(])", "+ "), (r"(?<=[\w)\]] )/ (?=[\w(])", "* "),
    (r"\b0x([0-9A-Fa-f]+)u?\b", None),        # constant / address / offset +1
    (r"\b([1-9][0-9]*)(?![.\w])", None),       # decimal +1
    (r"\b([0-9]+\.[0-9]+)f\b", "F"),           # float literal * 1.5
]
CFLAGS = "-O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w".split()


def incs():
    return ["-I" + GC, "-I" + GC + "/core", "-I" + GC + "/ported/rt"]


def all_srcs():
    return [os.path.join(GC, "frontend", "fe10_attract.c")] + [os.path.join(RACE, f) for f in ("rf_sound.c", "rf_quad.c")]


def mutants(lines, per, keep):
    sites = []
    for i, l in enumerate(lines):
        s = l.strip()
        if i not in keep or s.startswith(("#", "/*", "*", "//")) or not s:
            continue
        code = l.split("/*")[0].split("//")[0]
        for pat, rep in OPS:
            for m in re.finditer(pat, code):
                g = m.group(0)
                # the PPArg count of a pp_call (its 4th argument) is not a program site: the
                # same arguments are placed either way and the callee's dead argument
                # registers are not observable (docs/082 sec. 1.3); not mutated. fe10_attract.c spells
                # pp_call_v as its CV(addr, sig, lbl, n, ...) macro: same 4th argument (batch 11 audit)
                if rep is None and re.search(r"(?:pp_call_\w+|\bCV)\(0x[0-9A-Fa-f]+u?, \"[^\"]*\", \"[^\"]*\", $", code[:m.start()]):
                    continue
                if rep is None:
                    v = m.group(1)
                    new = ("0x%X%s" % (int(v, 16) + 1, "u" if g.endswith("u") else "")) if pat.startswith(r"\b0x") \
                        else str(int(v) + 1)
                elif rep == "F":
                    new = repr(float(m.group(1)) * 1.5) + "f"
                else:
                    new = rep
                nl = code[:m.start()] + new + code[m.end():] + l[len(code):]
                if nl != l:
                    sites.append((i, nl, "%s -> %s" % (g, new)))
        if re.match(r"^\s*(STF|STW|STH|STB|pp_st_\w+|pp_call_\w+)\(.*\);\s*$", code):
            sites.append((i, re.sub(r"\S.*", "/* deleted */;", l, count=1), "delete statement"))
    # round-robin over distinct lines
    bylines = {}
    for s in sites:
        bylines.setdefault(s[0], []).append(s)
    # stratified (docs/078 sec. 4): the lines are visited in an order that spreads any prefix
    # evenly over the whole function body (evenly spaced strides, then the lines in between),
    # so a small --per sample is representative; --per 100000 = every site
    keys = sorted(bylines)
    order, seen = [], set()
    n = len(keys)
    step = n
    while step >= 1 and len(order) < n:
        for i in range(0, n, max(1, step)):
            if keys[i] not in seen:
                seen.add(keys[i]); order.append(keys[i])
        step //= 2
    for ln in keys:
        if ln not in seen: order.append(ln)
    out, k = [], 0
    while len(out) < per and any(bylines.values()):
        ln = order[k % len(order)]
        if bylines[ln]:
            out.append(bylines[ln].pop(0))
        k += 1
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cases")
    ap.add_argument("--only")
    ap.add_argument("--per", type=int, default=16)
    ap.add_argument("--jobs", type=int, default=3)   # shared machine: at most 3 concurrent oracle runs
    a = ap.parse_args()
    scratch = os.path.join(os.environ.get("GC_BUILD_DIR", "/tmp/raceframe-build"), "rf_mut")
    os.makedirs(scratch, exist_ok=True)
    rt = GC + "/ported/rt/"
    maps = ["-m", HERE + "/ipa_maps_rf.txt"]
    # objects of every source once
    objs = {}
    for s in all_srcs():
        o = os.path.join(scratch, os.path.basename(s) + ".o")
        subprocess.run(["cc", "-c"] + CFLAGS + incs() + [s, "-o", o], check=True)
        objs[s] = o
    common = [HERE + "/oracle_rf.c", rt + "pp_registry.c", rt + "pp_fallback_rom.c", rt + "mipsi.c",
              GC + "/core/core.c", GC + "/core/os_shim.c"]
    base = os.path.join(scratch, "common.a")
    cobj = []
    for c in common:
        o = os.path.join(scratch, os.path.basename(c) + ".common.o")
        subprocess.run(["cc", "-c"] + CFLAGS + incs() + [c, "-o", o], check=True)
        cobj.append(o)
    names = [t for t in TARGETS if not a.only or t in a.only.split(",")]
    jobs = []
    for t in names:
        src = os.path.join(GC, TARGETS[t][0])
        lines = open(src).read().split("\n")
        h0 = hashlib.sha1(open(objs[src], "rb").read()).hexdigest()
        for k, (i, nl, what) in enumerate(mutants(lines, a.per, func_lines(lines, TARGETS[t][1]))):
            jobs.append((t, src, lines, h0, k, i, nl, what))

    def one(j):
        t, src, lines, h0, k, i, nl, what = j
        d = os.path.join(scratch, t, "m%d" % k)
        os.makedirs(d, exist_ok=True)
        c = os.path.join(d, os.path.basename(src))
        tl = list(lines); tl[i] = nl
        open(c, "w").write("\n".join(tl))
        o = os.path.join(d, "m.o")
        if subprocess.run(["cc", "-c"] + CFLAGS + incs() + [c, "-o", o], capture_output=True).returncode:
            return j, "uncompilable"
        if hashlib.sha1(open(o, "rb").read()).hexdigest() == h0:
            return j, "equivalent"
        exe = os.path.join(d, "oracle")
        others = [objs[s] for s in objs if s != src]
        if subprocess.run(["cc", "-o", exe, o] + others + cobj + ["-lz", "-lm"], capture_output=True).returncode:
            return j, "uncompilable"
        try:
            r = subprocess.run([exe, a.cases, "-f", t, "-x"] + maps, capture_output=True, timeout=1800)
            return j, "killed" if r.returncode else "survived"
        except subprocess.TimeoutExpired:
            return j, "killed"

    # FRAME mutants: the line only shapes the hand port's own stack frame
    # (PP_FRAME size, a frame-local offset fp+N, a spill into the caller's
    # home slots pp_sp+0..0xF). The oracle compares RDRAM + the caller frames
    # from sp+16 (docs/059 sec. 3), so such a mutant is observationally
    # equivalent by construction; it is run and reported, and counted
    # separately (never as killed).
    def frame_only(line):
        c = line.split("/*")[0]
        return bool(re.search(r"PP_FRAME(_ROM)?\(|^\s*const u32 \w+ = fp [+-] |STW\(pp_sp [+-] 0x[0-9A-Fa-f]\b"
                              r"|STW\(fp [+-] 0x1[04],|STW\(s_(basis|wheel),", c))

    # reviewed semantic equivalents (rftest/equivalent_mutants.txt): mutants the
    # object-code test cannot see as equivalent, e.g. a clamp's comparison at
    # its own bound (x > 3 -> x = 3 vs x >= 3 -> x = 3). One per line:
    # TARGET <tab> source-line substring <tab> mutation <tab> reason
    eqv = []
    ef = os.path.join(HERE, "equivalent_mutants.txt")
    if os.path.exists(ef):
        for l in open(ef):
            if l.strip() and not l.startswith("#"):
                f = l.rstrip("\n").split("\t")
                if len(f) >= 3:
                    eqv.append((f[0], f[1], f[2]))

    def reviewed_eq(t, line, what):
        return any(t == a and b in line and what == c for a, b, c in eqv)

    res = {}
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for j, v in ex.map(one, jobs):
            if v == "survived" and frame_only(j[2][j[5]]):
                v = "frame"
            if v == "survived" and reviewed_eq(j[0], j[2][j[5]], j[7]):
                v = "equivalent"
                print("EQUIV    %s line %d: %s   | %s (reviewed, rftest/equivalent_mutants.txt)" % (j[0], j[5] + 1, j[7], j[2][j[5]].strip()))
            res.setdefault(j[0], []).append((v, j))
            if v == "frame":
                print("FRAME    %s line %d: %s   | %s" % (j[0], j[5] + 1, j[7], j[2][j[5]].strip()))
            if v == "survived":
                print("SURVIVED %s line %d: %s   | %s" % (j[0], j[5] + 1, j[7], j[2][j[5]].strip()))
    bad = 0
    tk = tt = 0
    for t in names:
        r = res.get(t, [])
        killed = sum(v == "killed" for v, _ in r)
        surv = sum(v == "survived" for v, _ in r)
        eq = sum(v == "equivalent" for v, _ in r)
        fr = sum(v == "frame" for v, _ in r)
        tot = killed + surv
        tk += killed; tt += tot
        pct = 100.0 * killed / tot if tot else 100.0
        if pct < 80.0:
            bad = 1
        print("MUTATION %-16s %d/%d killed = %.1f%% (%d equivalent, %d frame-only)" % (t, killed, tot, pct, eq, fr))
    print("MUTATION total %d/%d = %.1f%%" % (tk, tt, 100.0 * tk / tt if tt else 100.0))
    return bad


if __name__ == "__main__":
    sys.exit(main())
