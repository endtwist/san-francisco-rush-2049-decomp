#!/usr/bin/env python3
"""tools/coverage/deadcode/label.py - purpose labels and themes for never-entered functions (docs/083 sec. 7).

Evidence gathered per function (all static, from the cartridge images):
  - inventory name / alt names / doc_notes; docs/*.md lines that mention the address
  - ASCII strings in .rodata/.data referenced through lui-pair constants
  - named globals touched (SFRush2049-decomp symbol_addrs + gamecore #defines)
  - named callees and callers
  - body shape: empty (jr ra), return-constant, thunk (one call), tiny setter/getter
  - similarity to an ENTERED function (Jaccard of opcode 4-grams, sizes within 25 %)
Theme rules are in theme(); hand-checked labels and INTERESTING notes come from
labels_manual.json (keyed image:addr). A label without a manual entry is a heuristic guess and
is marked 'guess'.
Output: tools/coverage/deadcode/labels.tsv
"""
import collections
import csv
import glob
import json
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
import graph as G  # noqa: E402
import classify as C  # noqa: E402


def opsig(w):
    op = w >> 26
    if op == 0:
        return (0, w & 0x3F)
    if op == 1:
        return (1, (w >> 16) & 31)
    if op == 0x11:
        return (0x11, (w >> 21) & 31, w & 0x3F)
    return (op,)


def grams(ins, n=4):
    s = [opsig(d["w"]) for d in ins if d["w"]]
    return {tuple(s[i:i + n]) for i in range(max(1, len(s) - n + 1))}


def main():
    g = json.load(open(G.OUT / "graph.json"))
    nodes, edges = g["nodes"], g["edges"]
    names = C.load_names()
    for k, n in nodes.items():
        names[("fn", n["addr"])] = n["name"]
    cls = {}
    for r in csv.DictReader((l for l in open(HERE / "classify.tsv") if not l.startswith("# ")), delimiter="\t"):
        cls["%s:%s" % (r["image"], r["addr"])] = r
    inv = {"%s:%s" % (r["image"], r["addr"]): r for r in csv.DictReader(open(ROOT / "tools/plan/inventory/functions.csv"))}
    ent = set()
    for r in csv.DictReader(open(ROOT / "tools/coverage/data/levels.tsv"), delimiter="\t"):
        if int(r["entered_calls"]) > 0:
            ent.add("%s:%s" % (r["image"], r["addr"]))
    imgs = G.B.load_images()
    ins = {}
    for k, n in nodes.items():
        b = G.image_bytes(imgs, n["image"], n["addr"], n["end"])
        ins[k] = G.decode([int.from_bytes(b[i:i + 4], "big") for i in range(0, len(b) - 3, 4)], n["addr"])
    # doc mentions
    docm = collections.defaultdict(list)
    for p in sorted(glob.glob(str(ROOT / "docs/0*.md"))):
        if "083" in p:
            continue
        for line in open(p, errors="ignore"):
            for m in re.finditer(r"0x(80[0-9A-Fa-f]{6})", line):
                a = int(m.group(1), 16)
                if len(docm[a]) < 3:
                    docm[a].append("%s: %s" % (Path(p).name[:3], line.strip()[:140]))
    # data bytes for strings
    data = [(img, lo, G.image_bytes(imgs, img, lo, hi)) for img, lo, hi in G.DATA]

    def string_at(img, a):
        for i2, lo, buf in data:
            if i2 == img and lo <= a < lo + len(buf):
                off = a - lo
                e = buf.find(b"\0", off, off + 120)
                if e - off >= 3:
                    s = buf[off:e]
                    if all(32 <= c < 127 for c in s):
                        return s.decode()
        return None

    calls_out = collections.defaultdict(set)
    calls_in = collections.defaultdict(set)
    for s, d, kind, pc in edges:
        if kind in ("call", "tail", "cptr"):
            calls_out[s].add(d)
            calls_in[d].add(s)
    live_grams = {k: grams(ins[k]) for k in ent if k in ins}
    manual = json.load(open(HERE / "labels_manual.json")) if (HERE / "labels_manual.json").exists() else {}

    rows = []
    for k, r in cls.items():
        n = nodes[k]
        I = ins[k]
        nz = [d for d in I if d["w"]]
        strs, globs_ = [], collections.Counter()
        for pc, v, kind in G.constants(I):
            for img in G.image_of(v, n["image"]):
                s = string_at(img, v)
                if s and s not in strs:
                    strs.append(s)
            nm = names.get(v)
            if nm:
                globs_[nm] += 1
            else:
                for off in range(4, 0x200, 4):
                    if names.get(v - off) and not isinstance(names.get(v - off), tuple):
                        globs_["%s+0x%X" % (names[v - off], off)] += 1
                        break
        shape = ""
        if len(nz) <= 2 and nz and nz[0]["k"] == "jr":
            shape = "empty (jr ra)"
        elif len(nz) <= 3 and any(d["k"] == "jr" for d in nz) and any(d["op"] == 0x09 and d["rt"] == 2 for d in nz):
            shape = "returns a constant"
        elif len(nz) <= 8 and sum(1 for d in nz if d["k"] == "jal") == 1:
            shape = "thunk (one call)"
        elif len(nz) <= 8 and not any(d["k"] == "jal" for d in nz):
            shape = "tiny leaf (%d instr)" % len(nz)
        # similarity
        sim = ""
        if len(nz) >= 12:
            mg = grams(I)
            best = (0, None)
            for lk, lg in live_grams.items():
                ln = nodes[lk]["end"] - nodes[lk]["addr"]
                if not (0.75 <= ln / max(1, n["end"] - n["addr"]) <= 1.33):
                    continue
                j = len(mg & lg) / max(1, len(mg | lg))
                if j > best[0]:
                    best = (j, lk)
            if best[0] >= 0.6:
                sim = "%.2f %s %s" % (best[0], nodes[best[1]]["name"], best[1].split(":")[1])
        callees = sorted({nodes[c]["name"] for c in calls_out[k] if c in nodes})
        callers = sorted({nodes[c]["name"] for c in calls_in[k] if c in nodes})
        ivr = inv.get(k, {})
        ev = {
            "name": n["name"], "alt": ivr.get("alt_names", ""), "doc": " | ".join(docm.get(n["addr"], [])[:2]),
            "strings": strs[:4], "globals": [x for x, _ in globs_.most_common(4)], "shape": shape, "similar": sim,
            "callees": callees[:6], "callers": callers[:4],
        }
        th, label, interesting, src = theme(k, n, r, ev, manual)
        rows.append((k, n, r, th, label, interesting, src, ev))
    with open(HERE / "labels.tsv", "w") as f:
        f.write("# docs/083 sec. 7: purpose label per never-entered function (tools/coverage/deadcode/label.py)\n")
        f.write("addr\timage\tname\tclass\ttheme\tlabel\tlabel_source\tinteresting\tevidence\n")
        for k, n, r, th, label, it, src, ev in sorted(rows, key=lambda x: (x[3], x[0])):
            e = "; ".join("%s=%s" % (a, b if isinstance(b, str) else ",".join(b)) for a, b in ev.items()
                          if b and a != "name")
            f.write("\t".join([r["addr"], n["image"], n["name"], r["class"], th, label, src, it,
                               e.replace("\t", " ")[:600]]) + "\n")
    c = collections.Counter(x[3] for x in rows)
    print(dict(sorted(c.items(), key=lambda x: -x[1])))
    print("interesting:", sum(1 for x in rows if x[5]))


LIB = {"libultra", "libc", "libm", "libgcc", "inflate", "boot_sched"}


def theme(k, n, r, ev, manual):
    m = manual.get(k)
    if m:
        return m["theme"], m["label"], m.get("interesting", ""), "manual"
    for pat, mm in manual.get("_patterns", {}).items() if isinstance(manual.get("_patterns"), dict) else []:
        pass
    c = r["class"].rstrip("*")
    sub = n["subsystem"]
    txt = " ".join([n["name"], ev["alt"], " ".join(ev["strings"])]).lower()   # docs excluded: too noisy
    if c == "f":
        return "not dead (counter blind spot / split)", "runs: " + r["condition"], "", "rule"
    if sub in LIB or (n["image"] == "static" and (C.MUSYX[0] <= n["addr"] < C.MUSYX[1] or n["addr"] >= 0x800277D0)):
        lab = ("MusyX SDK routine" if n["image"] == "static" and C.MUSYX[0] <= n["addr"] < 0x80027DD0 and sub not in LIB
               else "%s library: %s" % (sub or "lib", n["name"]))
        return "library code the game never calls", lab + " (guess from image range)" if "MusyX" in lab else lab, "", "rule"
    if re.search(r"debug|path edit|build|assert|printf|osSyncPrintf|crash|panic|profil|exit game", txt):
        return "debug/developer menus or overlays", "developer path (guess): " + (ev["strings"][0] if ev["strings"] else n["name"]), "", "rule"
    if re.search(r"\btest\b|diag", txt):
        return "test or diagnostic code", "test/diagnostic (guess)", "", "rule"
    if ev["shape"] in ("empty (jr ra)", "returns a constant"):
        return "stubs (compiled-out bodies)", ev["shape"], "", "rule"
    if ev["similar"]:
        return "unused variants of live functions", "variant of " + ev["similar"].split(" ", 1)[1] + " (opcode 4-gram Jaccard %s)" % ev["similar"].split()[0], "", "rule"
    if c in ("c", "d") and r["feature"] in ("obstacle", "web_site", "languages", "backward_mirror", "debug_menu",
                                            "battle_scoring_variants", "controller_absent", "expansion_pak"):
        return "unscripted modes/options (live, never played)", "%s path: %s" % (r["feature"], r["condition"][:90]), "", "rule"
    if c in ("c", "d"):
        return "rare path of a live feature", "%s path (guess): %s" % (r["feature"], r["condition"][:90]), "", "rule"
    if ev["shape"].startswith("thunk") or ev["shape"].startswith("tiny"):
        return "small unused helpers", "%s; touches %s" % (ev["shape"], ",".join(ev["globals"][:2]) or "-"), "", "rule"
    return "unknown", "unknown (%s, %d bytes; callees %s)" % (sub or "?", n["end"] - n["addr"], ",".join(ev["callees"][:3]) or "-"), "", "rule"


if __name__ == "__main__":
    main()
