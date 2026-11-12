#!/usr/bin/env python3
"""mutate_race.py FUNC[,FUNC...] [--jobs J]

Mutation check of the docs/043 race.c functions that are validated by the
ROM-vs-C oracle test/oracle_race.c (race_passed_checkpoint 0x800D24C8 and
race_rank_update 0x800D1AB0, plus the callees they reach as C:
race_finish_place, race_lap_time_record, race_split_time). Same operators
and equivalence rule as mutate_hand.py (docs/066 sec. 3), restricted to the
bodies of the named functions; killed = oracle_race FAILs, crashes or times
out. Env: GC_BUILD_DIR (scratch)."""
import argparse, concurrent.futures as cf, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RACE = os.path.abspath(os.path.join(HERE, ".."))
GC = os.path.abspath(os.path.join(RACE, ".."))
sys.path.insert(0, HERE)
from mutate_hand import mutants  # noqa: E402

CFLAGS = "-std=gnu11 -O2 -ffp-contract=off -w".split()
# race.c keeps ROM frames on the pp_rt shadow stack (race_rank_update)
PPINC = ["-I" + os.path.join(GC, "core"), "-I" + GC, "-I" + os.path.join(GC, "ported", "rt")]


def ranges(lines, funcs):
    """line index ranges [start, end) of each named top-level function body"""
    out = []
    for f in funcs:
        st = next(i for i, l in enumerate(lines) if re.match(r"^\w[\w\s\*]*\b%s\(" % re.escape(f), l))
        en = next(i for i in range(st + 1, len(lines)) if lines[i].startswith("}")) + 1
        out.append((st, en))
    return out


PPRT = [os.path.join(GC, "ported", "rt", "pp_registry.c"), os.path.join(GC, "ported", "rt", "pp_fallback_stub.c"),
        os.path.join(HERE, "pp_empty_registry.c")]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("funcs")
    ap.add_argument("--jobs", type=int, default=min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))
    a = ap.parse_args()
    scratch = os.path.join(os.environ.get("GC_BUILD_DIR", "/tmp/race-build"), "mutrace")
    src = os.path.join(RACE, "race.c")
    lines = open(src).read().split("\n")
    rs = ranges(lines, a.funcs.split(","))
    ms = [m for m in mutants(lines) if any(s <= m[0] < e for s, e in rs)]

    def build(text, tag):
        d = os.path.join(scratch, tag)
        os.makedirs(d, exist_ok=True)
        c = os.path.join(d, "race.c")
        open(c, "w").write(text)
        o = os.path.join(d, "race.o")
        if subprocess.run(["cc", "-c"] + CFLAGS + ["-I" + RACE] + PPINC + [c, "-o", o], capture_output=True).returncode:
            return None, None
        return o, hashlib.sha1(open(o, "rb").read()).hexdigest()

    _, h0 = build("\n".join(lines), "orig")

    def one(k):
        i, nl, what = ms[k]
        t = list(lines); t[i] = nl
        o, h = build("\n".join(t), "m%d" % k)
        if o is None:
            return k, "uncompilable"
        if h == h0:
            return k, "equivalent"
        exe = os.path.join(scratch, "m%d" % k, "oracle")
        r = subprocess.run(["cc"] + CFLAGS + ["-o", exe, os.path.join(HERE, "oracle_race.c"), os.path.join(HERE, "mipsi.c"), o,
                                               os.path.join(GC, "core", "core.c"), os.path.join(GC, "core", "os_shim.c")] + PPINC + PPRT + ["-lm"],
                           capture_output=True)
        if r.returncode:
            return k, "uncompilable"
        try:
            r = subprocess.run([exe, os.path.join(RACE, "fixtures", "oracle_base.fix")], capture_output=True, timeout=600)
            return k, "killed" if r.returncode else "survived"
        except subprocess.TimeoutExpired:
            return k, "killed"

    res = {}
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for k, v in ex.map(one, range(len(ms))):
            res[k] = v
            if v == "survived":
                print("SURVIVED line %d: %s   | %s" % (ms[k][0] + 1, ms[k][2], lines[ms[k][0]].strip()))
    killed = sum(v == "killed" for v in res.values())
    surv = sum(v == "survived" for v in res.values())
    tot = killed + surv
    print("MUTATION race.c [%s]: %d/%d killed = %.1f%% (%d equivalent, %d uncompilable, not counted)" %
          (a.funcs, killed, tot, 100.0 * killed / tot if tot else 100.0,
           sum(v == "equivalent" for v in res.values()), sum(v == "uncompilable" for v in res.values())))
    return 0 if tot and killed / tot >= 0.8 else 1


if __name__ == "__main__":
    sys.exit(main())
