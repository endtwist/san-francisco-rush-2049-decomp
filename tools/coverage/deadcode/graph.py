#!/usr/bin/env python3
"""tools/coverage/deadcode/graph.py - static reference graph over all code images (docs/083).

Images: static (boot: libultra, libc, inflate, MusyX boot tail, GSM islands), game, ovl1, ovl2,
inflated from the cartridge by tools/plan/inventory/build_inventory.load_images (sha-checked).
Function set: tools/plan/inventory/functions.csv + tools/coverage/data/extra_functions.csv.

Edges collected per function (with the site PC):
  call   jal T                      (direct call)
  tail   j T outside own body        (tail call / cross-function jump)
  bout   b/beq/... target outside own body (cross-function branch: boundary evidence)
  cptr   lui/addiu or lui/ori pair (or lui + load/store offset) whose value is a function start
  dref   any lui-pair constant (data address), kept for table-holder lookup
Data words: every aligned word outside code that equals a function start (pointer tables,
callback arrays, structs). Each is attached to the nearest code-referenced data label at or
below it (within 0x800 bytes) so the table's users ("holders") are known.

Also: fall-through (function whose predecessor does not end in an unconditional transfer).

Output: dumps/deadcode/graph.json (local, large) - consumed by classify.py.
"""
import bisect
import collections
import csv
import json
import os
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "tools/plan/inventory"))
import build_inventory as B  # noqa: E402

OUT = ROOT / "dumps/deadcode"
GAME_BASE, OVL_BASE = B.GAME_BASE, B.OVL_BASE

# data sections (docs/074 MANIFEST): (image, vram lo, vram hi)
DATA = [
    ("static", 0x8002AF80, 0x8002E8E0),
    ("game", 0x8010FD80, 0x801249F0),
    ("ovl1", 0x803AF978, 0x803B9A50),
    ("ovl2", 0x80393B34, 0x80394F70),
]
COND = {"beq", "bne", "blez", "bgtz", "bltz", "bgez", "beql", "bnel", "blezl", "bgtzl",
        "bltzl", "bgezl", "bc1t", "bc1f", "bc1tl", "bc1fl", "beqz", "bnez", "beqzl", "bnezl",
        "bltzal", "bgezal"}
UNCOND = {"b", "j", "jr"}


def load_functions():
    rows = []
    for r in csv.DictReader(open(ROOT / "tools/plan/inventory/functions.csv")):
        rows.append({"image": r["image"], "addr": int(r["addr"], 16), "end": int(r["end"], 16),
                     "name": r["name"], "subsystem": r["subsystem"]})
    for r in csv.DictReader(open(ROOT / "tools/coverage/data/extra_functions.csv")):
        a = int(r["addr"], 16)
        rows.append({"image": r["image"], "addr": a, "end": EXTRA_END.get(a, int(r["end"], 16)),
                     "name": r["name"], "subsystem": r["subsystem"]})
    return rows


# true extents of the 4 extra (MusyX override / asm island) functions, docs/074 MANIFEST
EXTRA_END = {0x800277D0: 0x800278BC, 0x800278C4: 0x80027978, 0x80027B44: 0x80027DD0,
             0x8002C5E0: 0x8002C5FC}


def add_gaps(imgs, rows):
    """Opaque code runs between inventory functions in the game image (not in the inventory)."""
    out = []
    by_img = collections.defaultdict(list)
    for f in rows:
        by_img[f["image"]].append(f)
    for img in ("game", "ovl1", "ovl2"):
        L = sorted(by_img[img], key=lambda f: f["addr"])
        for a, b in zip(L, L[1:]):
            if b["addr"] > a["end"]:
                by = image_bytes(imgs, img, a["end"], b["addr"])
                if any(by[i:i + 4] != b"\0\0\0\0" for i in range(0, len(by), 4)):
                    out.append({"image": img, "addr": a["end"], "end": b["addr"],
                                "name": "opaque_%08X" % a["end"], "subsystem": "", "gap": True})
    return out


def image_bytes(imgs, image, lo, hi):
    if image == "static":
        return imgs["rom"][lo - B.STATIC_DELTA:hi - B.STATIC_DELTA]
    base = GAME_BASE if image == "game" else OVL_BASE
    return imgs[image][lo - base:hi - base]


def image_of(addr, ctx):
    if addr < GAME_BASE:
        return ["static"]
    if addr < 0x80300000:
        return ["game"]
    if ctx in ("ovl1", "ovl2"):
        return [ctx]
    return ["ovl1", "ovl2"]


def decode(words, addr):
    """Minimal MIPS decode: list of dicts (pc, op, mnemonic class, regs, imm, target)."""
    out = []
    for i, w in enumerate(words):
        pc = addr + 4 * i
        op = w >> 26
        rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        imm = w & 0xFFFF
        simm = imm - 0x10000 if imm & 0x8000 else imm
        d = {"pc": pc, "w": w, "op": op, "rs": rs, "rt": rt, "rd": rd, "imm": imm, "simm": simm}
        if op == 3:
            d["k"] = "jal"; d["t"] = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        elif op == 2:
            d["k"] = "j"; d["t"] = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        elif op == 0 and (w & 0x3F) == 8:
            d["k"] = "jr"
        elif op == 0 and (w & 0x3F) == 9:
            d["k"] = "jalr"
        elif op in (4, 5, 6, 7, 20, 21, 22, 23):
            d["k"] = "br"; d["t"] = (pc + 4 + (simm << 2)) & 0xFFFFFFFF
            d["uncond"] = (op == 4 and rs == 0 and rt == 0)
            d["likely"] = op >= 20
        elif op == 1 and rt in (0, 1, 2, 3, 16, 17):
            d["k"] = "br"; d["t"] = (pc + 4 + (simm << 2)) & 0xFFFFFFFF
            d["uncond"] = (rt == 1 and rs == 0)  # bgez zero = b
            d["likely"] = rt in (2, 3)
            if rt in (16, 17):
                d["k"] = "bral"
        elif op == 0x11 and rs == 8:
            d["k"] = "br"; d["t"] = (pc + 4 + (simm << 2)) & 0xFFFFFFFF
            d["uncond"] = False; d["likely"] = bool(rt & 2)
        elif op == 0x0F:
            d["k"] = "lui"
        elif op in (0x09, 0x0D):
            d["k"] = "alui"
        elif op in (0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x31, 0x35, 0x37):
            d["k"] = "load"
        elif op in (0x28, 0x29, 0x2B, 0x39, 0x3D, 0x3F):
            d["k"] = "store"
        else:
            d["k"] = ""
        out.append(d)
    return out


def constants(ins):
    """lui-pair constants: list of (pc, value, kind) kind in addr/load/store."""
    hi = {}
    res = []
    for d in ins:
        k = d["k"]
        if k == "lui":
            hi[d["rt"]] = d["imm"] << 16
            continue
        if k == "alui" and d["rs"] in hi:
            v = (hi[d["rs"]] + (d["simm"] if d["op"] == 0x09 else d["imm"])) & 0xFFFFFFFF
            res.append((d["pc"], v, "addr"))
            if d["rt"] != d["rs"]:
                hi.pop(d["rt"], None)
            continue
        if k in ("load", "store") and d["rs"] in hi:
            v = (hi[d["rs"]] + d["simm"]) & 0xFFFFFFFF
            res.append((d["pc"], v, k))
            if k == "load" and d["rt"] != d["rs"]:
                hi.pop(d["rt"], None)
            continue
        # any other writer of rt/rd kills the lui value (cheap approximation)
        if d["op"] == 0:
            hi.pop(d["rd"], None)
        elif k not in ("store", "br", "jal", "j", "jr", "jalr", "bral"):
            hi.pop(d["rt"], None)
    return res


def main():
    imgs = B.load_images()
    fns = load_functions()
    fns += add_gaps(imgs, fns)
    by_key = {(f["image"], f["addr"]): f for f in fns}
    starts = collections.defaultdict(list)
    for f in fns:
        starts[f["image"]].append(f["addr"])
    for v in starts.values():
        v.sort()

    def containing(img, a):
        s = starts[img]
        i = bisect.bisect_right(s, a) - 1
        if i >= 0:
            f = by_key[(img, s[i])]
            if f["addr"] <= a < f["end"]:
                return f
        return None

    def fkey(f):
        return "%s:0x%08X" % (f["image"], f["addr"])

    nodes = {}
    edges = []           # (src_key, dst_key, kind, site_pc)
    interior = []        # call/branch into the middle of another function
    dconsts = collections.defaultdict(list)   # data address constant -> [(fkey, pc)]
    code = {}
    for f in fns:
        b = image_bytes(imgs, f["image"], f["addr"], f["end"])
        words = [int.from_bytes(b[i:i + 4], "big") for i in range(0, len(b) - 3, 4)]
        ins = decode(words, f["addr"])
        code[fkey(f)] = ins
        k = fkey(f)
        def is_end(d):
            return d["k"] in ("jr", "j") or (d["k"] == "br" and d.get("uncond")) or d["w"] == 0x42000018
        nz = [d for d in ins if d["w"] != 0]
        ends_uncond = bool(nz) and (is_end(nz[-1]) or (len(nz) >= 2 and is_end(nz[-2])))
        nodes[k] = {"image": f["image"], "addr": f["addr"], "end": f["end"], "name": f["name"],
                    "subsystem": f["subsystem"], "ends_uncond": ends_uncond,
                    "jalr": any(d["k"] == "jalr" for d in ins), "gap": f.get("gap", False)}
        for d in ins:
            if d["k"] in ("jal", "j", "br", "bral"):
                t = d["t"]
                if f["addr"] <= t < f["end"]:
                    continue
                kind = {"jal": "call", "j": "tail", "br": "bout", "bral": "call"}[d["k"]]
                for img in image_of(t, f["image"]):
                    g = by_key.get((img, t))
                    if g:
                        edges.append((k, fkey(g), kind, d["pc"]))
                    else:
                        c = containing(img, t)
                        if c:
                            interior.append((k, fkey(c), kind, d["pc"], t))
        for pc, v, kind in constants(ins):
            hit = False
            for img in image_of(v, f["image"]):
                g = by_key.get((img, v))
                if g and kind == "addr":
                    edges.append((k, fkey(g), "cptr", pc))
                    hit = True
            if not hit:
                dconsts[v].append((k, pc, kind))
    # fall-through: previous function (same image, contiguous) not ending unconditionally
    falls = []
    for img, s in starts.items():
        for a, b2 in zip(s, s[1:]):
            fa = by_key[(img, a)]
            if fa["end"] == b2 and not nodes["%s:0x%08X" % (img, a)]["ends_uncond"]:
                falls.append(("%s:0x%08X" % (img, a), "%s:0x%08X" % (img, b2)))
    # data words equal to a function start
    labels = collections.defaultdict(list)  # image -> sorted referenced data addrs
    for v, refs in dconsts.items():
        for img in image_of(v, refs[0][0].split(":")[0]):
            labels[img].append(v)
    for img in labels:
        labels[img] = sorted(set(labels[img]))
    drefs = []
    dd = []   # data words pointing into a data section (struct -> table pointers)
    for img, lo, hi in DATA:
        buf = image_bytes(imgs, img, lo, hi)
        for off in range(0, len(buf) - 3, 4):
            w = int.from_bytes(buf[off:off + 4], "big")
            for img2, lo2, hi2 in DATA:
                if lo2 <= w < hi2 and img2 in image_of(w, img):
                    dd.append((img, lo + off, img2, w))
    for img, lo, hi in DATA:
        buf = image_bytes(imgs, img, lo, hi)
        for off in range(0, len(buf) - 3, 4):
            w = int.from_bytes(buf[off:off + 4], "big")
            if not (0x80000400 <= w < 0x80400000):
                continue
            loc = lo + off
            for tgt in image_of(w, img):
                g = by_key.get((tgt, w))
                if not g:
                    continue
                L = labels.get(img, [])
                i = bisect.bisect_right(L, loc) - 1
                lab = L[i] if i >= 0 and loc - L[i] <= 0x800 else None
                holders = []
                if lab is not None:
                    holders = sorted({r[0] for r in dconsts[lab] if image_of(lab, r[0].split(":")[0]) and img in image_of(lab, r[0].split(":")[0])})
                drefs.append({"loc": loc, "loc_image": img, "dst": fkey(g), "label": lab,
                              "holders": holders})
    # data words pointing at a data label that holds function pointers (2nd level tables)
    OUT.mkdir(parents=True, exist_ok=True)
    json.dump({"nodes": nodes, "edges": edges, "interior": interior, "falls": falls,
               "drefs": drefs, "dd": dd,
               "dconsts": {"0x%08X" % v: r for v, r in dconsts.items()}},
              open(OUT / "graph.json", "w"))
    print("graph: %d functions, %d edges (%s), %d interior, %d fall-through pairs, %d data pointer words"
          % (len(nodes), len(edges), dict(collections.Counter(e[2] for e in edges)), len(interior),
             len(falls), len(drefs)))


if __name__ == "__main__":
    main()
