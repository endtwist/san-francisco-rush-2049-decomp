#!/usr/bin/env python3
"""Concatenate the four audit slices into one table and one rules document.

Inputs:  address_audit_{a,b,c,d}.tsv / .md
Outputs: address_audit.tsv (one table, common columns) and address_audit.md
Usage:   python3 tools/native/address_audit_merge.py
Deterministic; the slice files stay as the per-slice source of record.
"""
import csv, os, re, collections

HERE = os.path.dirname(os.path.abspath(__file__))
COLS = ["id", "slice", "file", "function", "line", "class", "slice_category",
        "subcategory", "risk", "traced", "trace_evidence", "relies_on",
        "native_replacement", "rule", "production"]
CLASSES = ["ADDR_VALUE", "PTR_ARITH", "OUT_OF_RECORD", "PUNNING", "PRIOR_MEM",
           "DMA_CACHE_SEG", "EMU_FRAME", "ALLOC_ORDER", "SYNC_LOCK"]


def rd(s):
    with open(os.path.join(HERE, f"address_audit_{s}.tsv"), newline="") as f:
        lines = [l for l in f if not l.startswith("# ")]
    return list(csv.DictReader(lines, delimiter="\t", quoting=csv.QUOTE_NONE))


def clean(v):
    return re.sub(r"\s+", " ", (v or "").replace("\t", " ")).strip()


def cls_b(r):
    return {"ADDR_VALUE": "ADDR_VALUE", "PTR_ARITH": "PTR_ARITH", "PUN": "PUNNING",
            "OOB": "OUT_OF_RECORD", "DMA_SEG": "DMA_CACHE_SEG", "PRIOR": "PRIOR_MEM"}[r["category"]]


def cls_c(r):
    c = r["category"]
    if c.startswith("addr-"): return "ADDR_VALUE"
    if c.startswith("ptr-"): return "PTR_ARITH"
    if c == "oor": return "OUT_OF_RECORD"
    if c.startswith("pun-"): return "PUNNING"
    if c.startswith("prior-"): return "PRIOR_MEM"
    if c.startswith(("dma-", "seg-")) or c == "gfx-task": return "DMA_CACHE_SEG"
    if c.startswith("stack-"): return "EMU_FRAME"
    if c == "alloc-order": return "ALLOC_ORDER"
    if c == "sync-lock": return "SYNC_LOCK"
    raise KeyError(c)


def cls_d(r):
    c = r["category"]; sub = r["subcategory"]
    if c == "AV": return "ADDR_VALUE"
    if c == "PA": return "PTR_ARITH"
    if c == "OR": return "OUT_OF_RECORD"
    if c == "TP": return "PUNNING"
    if c == "DM": return "DMA_CACHE_SEG"
    if c == "PC":
        if sub.startswith("PC5"): return "ALLOC_ORDER"
        if sub.startswith("PC7"): return "EMU_FRAME"
        return "PRIOR_MEM"
    raise KeyError(c)


def tr_a(t):
    k = t.split(":")[0]
    return {"site": "line", "fn": "func", "port": "func", "no": "no", "n/a": "n/a"}.get(k, k)


def tr_c(t):
    if t.startswith("yes"): return "line"
    if t.startswith(("function ran", "file ran")): return "func"
    if t.startswith("host code"): return "host"
    return "no"


rows = []
for r in rd("a"):
    rows.append(dict(slice="A", file=r["file"], function=r["function"], line=r["line"],
        cls=r["category"], slice_category=r["category"], subcategory=r["subcategory"], risk="",
        traced=tr_a(r["traced"]), trace_evidence=r["traced"], relies_on=r["relies_on"],
        native_replacement=r["native_replacement"], rule="",
        production="no" if r["traced"] == "n/a" else "yes"))
for r in rd("b"):
    rows.append(dict(slice="B", file=r["file"], function=r["function"], line=r["line"],
        cls=cls_b(r), slice_category=r["category"], subcategory=r["subcategory"], risk="",
        traced={"yes": "func", "no": "no", "host": "host", "n/a": "n/a"}.get(r["traced_in_22_sessions"], r["traced_in_22_sessions"]), trace_evidence=r["trace_evidence"],
        relies_on=r["relies_on"], native_replacement=r["native_replacement"],
        rule=r["rule"], production="yes"))
for r in rd("c"):
    rows.append(dict(slice="C", file=r["file"], function=r["function"], line=r["line"],
        cls=cls_c(r), slice_category=r["category"], subcategory=r["basis"], risk=r["risk"],
        traced=tr_c(r["seen_in_22_sessions"]), trace_evidence=r["seen_in_22_sessions"],
        relies_on=r["relies_on"], native_replacement=r["native_replacement"], rule="",
        production="yes"))
for r in rd("d"):
    rows.append(dict(slice="D", file=r["file"], function=r["function"], line=r["line"],
        cls=cls_d(r), slice_category=r["category"], subcategory=r["subcategory"], risk="",
        traced={"yes": "line", "func": "func", "no": "no", "n/a": "n/a"}[r["in_22_sessions"]],
        trace_evidence=r["trace_evidence"], relies_on=r["relies_on"],
        native_replacement=r["native_replacement"], rule="", production=r["production"]))

seq = collections.Counter()
for r in rows:
    seq[r["slice"]] += 1
    r["id"] = r["slice"] + "%05d" % seq[r["slice"]]
rows.sort(key=lambda r: (r["file"], int(r["line"] or 0), r["slice"], r["id"]))

with open(os.path.join(HERE, "address_audit.tsv"), "w", newline="") as f:
    w = csv.writer(f, delimiter="\t", quoting=csv.QUOTE_NONE, escapechar="\\", lineterminator="\n")
    w.writerow(COLS)
    for r in rows:
        w.writerow([clean(r["cls"] if c == "class" else r.get(c, "")) for c in COLS])

cnt = collections.Counter((r["cls"], r["slice"]) for r in rows)
tot = collections.Counter(r["cls"] for r in rows)
out = []
out.append("# Address audit: one table, one rules document\n")
out.append("Source of truth for Stage 2 conversion lanes. The table is `tools/native/address_audit.tsv`, "
           "generated by `tools/native/address_audit_merge.py` from the four slices "
           "(`address_audit_{a,b,c,d}.tsv/.md`, kept as the per-slice record). Columns: "
           + ", ".join("`%s`" % c for c in COLS) + ". `class` is the common category; `slice_category` and "
           "`subcategory` keep the slice's own labels (for slice C, `subcategory` is the basis: detector, manual or trace). "
           "`traced`: `line` the row's line ran in the 22 sessions, `func` only the function ran (or the slice "
           "states function-level evidence), `no` not reached, `host` host code with no recorder, `n/a` not game code. "
           "Ids are `<slice><seq>` in each slice's file order (the slice ids of B, C and D are in the slice files).\n")
out.append("## Counts by category\n")
out.append("| class | A frontend+hud | B audio | C physics..track | D rest | total |\n|---|---:|---:|---:|---:|---:|")
for c in CLASSES:
    out.append("| %s | %d | %d | %d | %d | %d |" % (c, cnt[(c, "A")], cnt[(c, "B")], cnt[(c, "C")], cnt[(c, "D")], tot[c]))
out.append("| total | %d | %d | %d | %d | %d |\n" % tuple([sum(cnt[(c, s)] for c in CLASSES) for s in "ABCD"] + [len(rows)]))
tc = collections.Counter(r["traced"] for r in rows)
out.append("Rows by trace evidence: " + ", ".join("%s %d" % (k, tc[k]) for k in sorted(tc)) + ". "
           "Rows with `production=no` (slice A harness cluster, slice D oracle-only files): %d.\n"
           % sum(1 for r in rows if r["production"] == "no"))
out.append("Class mapping from the slices: A uses the common names. B: PUN=PUNNING, OOB=OUT_OF_RECORD, DMA_SEG=DMA_CACHE_SEG, PRIOR=PRIOR_MEM. "
           "C: addr-*=ADDR_VALUE, ptr-*=PTR_ARITH, oor=OUT_OF_RECORD, pun-*=PUNNING, prior-*=PRIOR_MEM, dma-*/seg-*/gfx-task=DMA_CACHE_SEG, "
           "stack-*=EMU_FRAME, alloc-order=ALLOC_ORDER, sync-lock=SYNC_LOCK. D: AV=ADDR_VALUE, PA=PTR_ARITH, OR=OUT_OF_RECORD, TP=PUNNING, "
           "DM=DMA_CACHE_SEG, PC1/PC3=PRIOR_MEM, PC5=ALLOC_ORDER, PC7=EMU_FRAME.\n")
out.append("The four slices wrote their own findings and rules. They are reproduced below, one part per slice, headings demoted one level. "
           "Where parts differ on a point, the stricter rule applies; `references/native-design.md` (\"Rules the native code follows\") lists the common rules.\n")
names = {"a": "A: game/frontend and game/hud", "b": "B: game/audio", "c": "C: physics, cars, ai, camera, render, track",
         "d": "D: race, modes, battle, unlocks, objects, save, input, boot, crash, debugmenu, core, libultra, memory, inflate, math, libc, runtime"}
for s in "abcd":
    out.append("\n---\n\n## Part %s\n" % names[s])
    for l in open(os.path.join(HERE, f"address_audit_{s}.md")).read().rstrip("\n").split("\n"):
        out.append(("#" + l) if l.startswith("#") else l)
open(os.path.join(HERE, "address_audit.md"), "w").write("\n".join(out) + "\n")
print(len(rows), dict(tot))
