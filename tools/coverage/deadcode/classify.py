#!/usr/bin/env python3
"""tools/coverage/deadcode/classify.py - classify every never-entered inventory function (docs/083).

Inputs: dumps/deadcode/graph.json (graph.py), tools/coverage/data/levels.tsv (entered_calls),
tools/coverage/data/reach/*.tsv (extras + gap code), the inventory, features.json,
names from SFRush2049-decomp/symbol_addrs.us.txt and gamecore #defines.

Classes (one primary class per function, first match wins):
  f  boundary / counter blind spot: entered by fall-through or a cross-function branch from
     other code (inventory split error), or started by osCreateThread / exception vector
  c  called directly (jal/j) by an entered function: the call site is guarded by a condition no
     session met; the guard branch is decoded and described
  d  address taken by entered code (lui pair in code) or sits in a data table that entered code
     uses (table label, index); selected by a state / index / callback registration
  c* / d*  reachable only through other never-entered functions whose root is c / d
     (written as class c or d with 'via ROOT' evidence; counted separately as transitive)
  e  OS / library code (libultra, libc, libm, libgcc, inflate, MusyX SDK) linked but not reachable
     from entered code
  b  referenced only by never-entered, unreachable code (dead cluster): roots listed
  a  no reference anywhere (no call, no pointer constant, no data word)
Output: tools/coverage/deadcode/classify.tsv, dumps/deadcode/conditions.json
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

LIB_SUBS = {"libultra", "libc", "libm", "libgcc", "inflate", "boot_sched"}
MUSYX = (0x8000F680, 0x800277D0)
OSCREATETHREAD = 0x80006F30


def hx(v):
    return "0x%08X" % v


def load_names():
    names = {}
    for line in open(ROOT / "SFRush2049-decomp/symbol_addrs.us.txt", errors="ignore"):
        m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]{8})", line)
        if m and "type:func" not in line:
            names.setdefault(int(m.group(2), 16), m.group(1))
    cnt = collections.defaultdict(collections.Counter)
    for p in glob.glob(str(ROOT / "gamecore/**/*.[ch]"), recursive=True):
        try:
            txt = open(p, errors="ignore").read()
        except OSError:
            continue
        for m in re.finditer(r"#define\s+([A-Za-z_]\w*)\s+\(?(0x80[0-9A-Fa-f]{6})u?\)?", txt):
            cnt[int(m.group(2), 16)][m.group(1)] += 1
    for a, c in cnt.items():
        if a not in names:
            names[a] = c.most_common(1)[0][0]
    return names


def entered_set(nodes):
    ent = {}
    for r in csv.DictReader(open(ROOT / "tools/coverage/data/levels.tsv"), delimiter="\t"):
        ent["%s:%s" % (r["image"], r["addr"])] = int(r["entered_calls"])
    # extras + anything in the reach files (calls + tails), all sessions
    for p in glob.glob(str(ROOT / "tools/coverage/data/reach/*.tsv")):
        for line in open(p):
            if line.startswith("#") or line.startswith("phase"):
                continue
            f = line.rstrip("\n").split("\t")
            if len(f) < 6:
                continue
            k = "%s:%s" % (f[1], f[2])
            if k in nodes and k not in ent:
                ent[k] = 0
            if k in nodes and (f[1], f[2]) and k not in ent:
                pass
            if k in nodes and k.split(":")[1] in ("0x800277D0", "0x800278C4", "0x80027B44", "0x8002C5E0"):
                ent[k] = ent.get(k, 0) + int(f[3]) + int(f[4])
    return ent


class Dis:
    """Branch-guard extraction on the decoded instruction list of one function."""
    REG = ["zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5",
           "t6", "t7", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1",
           "gp", "sp", "fp", "ra"]

    def __init__(self, ins, names, fname):
        self.ins = ins
        self.idx = {d["pc"]: i for i, d in enumerate(ins)}
        self.names = names
        self.fname = fname
        self.data = None
        self.tgts = collections.defaultdict(list)
        for d in ins:
            if d["k"] == "br" and d["t"] in self.idx:
                self.tgts[d["t"]].append(d["pc"])

    def is_xfer(self, d):
        return d["k"] in ("br", "j", "jr")

    def uncond(self, d):
        return d["k"] in ("j", "jr") or (d["k"] == "br" and d.get("uncond"))

    def block_start(self, i):
        j = i
        while j > 0:
            if self.ins[j]["pc"] in self.tgts:
                break
            if j >= 2 and self.is_xfer(self.ins[j - 2]):
                break
            j -= 1
        return j

    def jump_table(self, j):
        """targets of the jump table used by 'jr rX' at index j: (table base, [pc...], switch desc)"""
        reg = self.ins[j]["rs"]
        for i in range(j - 1, max(-1, j - 12), -1):
            d = self.ins[i]
            if self.wreg(d) != reg:
                continue
            if d["k"] != "load":
                return None
            base = self.const_of(d["rs"], i)
            if base is None:
                # lui at, hi ; addu at, at, idx ; lw rX, lo(at)
                for k in range(i - 1, max(-1, i - 8), -1):
                    e = self.ins[k]
                    if self.wreg(e) == d["rs"] and e["op"] == 0 and (e["w"] & 0x3F) == 0x21:
                        for r in (e["rs"], e["rt"]):
                            c = self.const_of(r, k)
                            if c is not None and (c & 0xFFFF) == 0:
                                base = c
                        break
            if base is None:
                return None
            tb = (base + d["simm"]) & 0xFFFFFFFF
            lo_pc, hi_pc = self.ins[0]["pc"], self.ins[-1]["pc"]
            tg = []
            for lo, buf in self.data or []:
                if lo <= tb < lo + len(buf):
                    off = tb - lo
                    while off + 4 <= len(buf):
                        w = int.from_bytes(buf[off:off + 4], "big")
                        if not (lo_pc <= w <= hi_pc) or w not in self.idx:
                            break
                        tg.append(w)
                        off += 4
            sw = "?"
            for k in range(j - 1, max(-1, j - 16), -1):
                if self.ins[k]["op"] == 0x0B:  # sltiu bound check
                    sw = "%s (cases < %d)" % (self.desc(self.ins[k]["rs"], k), self.ins[k]["simm"])
                    break
            return tb, tg, sw
        return None

    def cfg(self):
        if hasattr(self, "_cfg"):
            return self._cfg
        n = len(self.ins)
        lead = {0}
        jt = {}
        for i, d in enumerate(self.ins):
            if d["k"] in ("br", "j", "jr"):
                if i + 2 < n:
                    lead.add(i + 2)
                if d["k"] == "br" and d["t"] in self.idx:
                    lead.add(self.idx[d["t"]])
                if d["k"] == "jr" and d["rs"] != 31:
                    t = self.jump_table(i)
                    if t:
                        jt[i] = t
                        for pc in t[1]:
                            lead.add(self.idx[pc])
        lead = sorted(x for x in lead if x < n)
        bid = {}
        blocks = []
        for b, s in enumerate(lead):
            e = lead[b + 1] if b + 1 < len(lead) else n
            blocks.append((s, e))
            for i in range(s, e):
                bid[i] = b
        EXIT = len(blocks)
        succ = collections.defaultdict(list)   # b -> [(b2, label)]
        for b, (s, e) in enumerate(blocks):
            t = e - 2 if e - 2 >= s and self.ins[e - 2]["k"] in ("br", "j", "jr") else e - 1
            d = self.ins[t]
            if d["k"] == "br":
                tgt = bid.get(self.idx.get(d["t"], -1), EXIT)
                if d.get("uncond"):
                    succ[b].append((tgt, None))
                else:
                    succ[b].append((tgt, (t, "taken")))
                    succ[b].append((b + 1 if b + 1 < EXIT else EXIT, (t, "not-taken")))
            elif d["k"] == "j" or (d["k"] == "jr" and d["rs"] == 31):
                succ[b].append((EXIT, None))
            elif d["k"] == "jr":
                if t in jt:
                    tb, tg, sw = jt[t]
                    for ci, pc in enumerate(tg):
                        succ[b].append((bid[self.idx[pc]], (t, "switch on %s: case %d of jump table %s" % (sw, ci, hx(tb)))))
                else:
                    succ[b].append((EXIT, None))
            else:
                succ[b].append((b + 1 if b + 1 < EXIT else EXIT, None))
        # post-dominators (iterative)
        allb = set(range(EXIT + 1))
        pdom = {b: set(allb) for b in range(EXIT)}
        pdom[EXIT] = {EXIT}
        changed = True
        while changed:
            changed = False
            for b in reversed(range(EXIT)):
                ss = [x for x, _ in succ[b]]
                new = set.intersection(*(pdom[x] for x in ss)) if ss else set()
                new = new | {b}
                if new != pdom[b]:
                    pdom[b] = new
                    changed = True
        self._cfg = (blocks, bid, succ, pdom, EXIT)
        return self._cfg

    def guards(self, site_pc, limit=4):
        """Branches the call site is directly control dependent on (post-dominator CD)."""
        blocks, bid, succ, pdom, EXIT = self.cfg()
        S = bid[self.idx[site_pc]]
        out = []
        for A in range(EXIT):
            for B, lab in succ[A]:
                if lab is None or B == EXIT:
                    continue
                if S in pdom[B] and not (S in pdom[A] and S != A):
                    t, pol = lab
                    d = self.ins[t]
                    if d["k"] == "jr":
                        out.append((None, pol))
                    else:
                        out.append((d, pol))
        # nearest (highest pc) first
        out.sort(key=lambda x: -(x[0]["pc"] if x[0] else 0))
        return out[:limit]

    def gname(self, a):
        n = self.names.get(a)
        if n:
            return "%s[%s]" % (hx(a), n)
        # nearest named base within 0x400
        best = None
        for off in range(0, 0x400, 4):
            if a - off in self.names:
                best = (a - off, off)
                break
        if best:
            return "%s[%s+0x%X]" % (hx(a), self.names[best[0]], best[1])
        return hx(a)

    def const_of(self, reg, i, depth=0):
        """constant value of reg before instruction i (lui/addiu/ori chain), or None"""
        for j in range(i - 1, max(-1, i - 40), -1):
            d = self.ins[j]
            w = self.wreg(d)
            if w != reg:
                continue
            if d["k"] == "lui":
                return d["imm"] << 16
            if d["k"] == "alui" and depth < 3:
                b = self.const_of(d["rs"], j, depth + 1) if d["rs"] else 0
                if b is None:
                    return None
                return (b + (d["simm"] if d["op"] == 0x09 else d["imm"])) & 0xFFFFFFFF
            return None
        return None

    @staticmethod
    def wreg(d):
        op = d["op"]
        if d["k"] in ("br", "j", "jr", "store") or op in (0x11, 0x31, 0x35, 0x39, 0x3D):
            return None
        if d["k"] in ("jal", "jalr"):
            return 2  # treat v0 as the call result
        if op == 0:
            return d["rd"]
        return d["rt"]

    def desc(self, reg, i, depth=0):
        if reg == 0:
            return "0"
        for j in range(i - 1, max(-1, i - 24), -1):
            d = self.ins[j]
            if d["k"] == "jal" and reg in (2, 3):
                return "%s()" % self.fn_name(d["t"])
            if d["k"] == "jalr" and reg in (2, 3):
                return "(*ptr)()"
            if self.wreg(d) != reg:
                continue
            if depth > 3:
                return self.REG[reg]
            op = d["op"]
            if d["k"] == "load":
                base = self.const_of(d["rs"], j)
                sz = {0x20: "s8", 0x24: "u8", 0x21: "s16", 0x25: "u16", 0x23: "u32", 0x27: "u32"}.get(op, "w")
                if base is not None:
                    return "%s %s" % (sz, self.gname((base + d["simm"]) & 0xFFFFFFFF))
                return "%s %s+0x%X" % (sz, self.desc(d["rs"], j, depth + 1), d["simm"] & 0xFFFFFFFF)
            if op == 0x0C:
                return "(%s & 0x%X)" % (self.desc(d["rs"], j, depth + 1), d["imm"])
            if op in (0x0A, 0x0B):
                return "(%s < %d)" % (self.desc(d["rs"], j, depth + 1), d["simm"])
            if op == 0x0D:
                return "(%s | 0x%X)" % (self.desc(d["rs"], j, depth + 1), d["imm"])
            if op == 0x0E:
                return "(%s ^ 0x%X)" % (self.desc(d["rs"], j, depth + 1), d["imm"])
            if op == 0x09:
                if d["rs"] == 0:
                    return "%d" % d["simm"]
                c = self.const_of(reg, j + 1)
                if c is not None:
                    return self.gname(c)
                return "(%s + %d)" % (self.desc(d["rs"], j, depth + 1), d["simm"])
            if op == 0x0F:
                return hx(d["imm"] << 16)
            if op == 0:
                fn = d["w"] & 0x3F
                if fn in (0x21, 0x25) and (d["rt"] == 0 or d["rs"] == 0):
                    return self.desc(d["rs"] or d["rt"], j, depth + 1)
                sym = {0x2A: "<", 0x2B: "<u", 0x24: "&", 0x25: "|", 0x21: "+", 0x23: "-", 0x26: "^",
                       0x00: "<<", 0x02: ">>", 0x03: ">>"}.get(fn)
                if fn in (0x00, 0x02, 0x03):
                    return "(%s %s %d)" % (self.desc(d["rt"], j, depth + 1), sym, (d["w"] >> 6) & 31)
                if sym:
                    return "(%s %s %s)" % (self.desc(d["rs"], j, depth + 1), sym,
                                           self.desc(d["rt"], j, depth + 1))
            return self.REG[reg]
        return self.REG[reg] + "@entry" if reg in (4, 5, 6, 7) else self.REG[reg]

    def fn_name(self, a):
        return self.names.get(("fn", a), hx(a))

    def describe(self, b, pol):
        if b is None:
            return pol
        i = self.idx[b["pc"]]
        op, rs, rt = b["op"], b["rs"], b["rt"]
        A = self.desc(rs, i)
        if op == 0x11:
            cond = "fpcc" + (" true" if b["rt"] & 1 else " false")
        elif op in (4, 20):
            cond = "%s == %s" % (A, self.desc(rt, i))
        elif op in (5, 21):
            cond = "%s != %s" % (A, self.desc(rt, i))
        elif op in (6, 22):
            cond = "%s <= 0" % A
        elif op in (7, 23):
            cond = "%s > 0" % A
        elif op == 1:
            cond = "%s %s 0" % (A, "<" if rt in (0, 2, 16) else ">=")
        else:
            cond = "?"
        if pol == "not-taken":
            return "NOT(%s) @%s" % (cond, hx(b["pc"]))
        return "(%s) @%s" % (cond, hx(b["pc"]))


# ---- features: keyword rules over caller/callee names, condition text, subsystem -------------
FEATURE_RULES = [
    (r"pfs|Pfs|pak|Pak|note|eeprom|Eeprom|osMotor|rumble|motor", "pak_errors"),
    (r"ghost", "ghost_race"),
    (r"credit", "credits"),
    (r"debug|path_edit|PathEdit", "debug_menu"),
    (r"obstacle", "obstacle"),
    (r"stunt|trick|wing", "stunt"),
    (r"battle|weapon|coin", "battle"),
    (r"lang", "languages"),
    (r"\bPAL\b|osViModePal|Mpal|osTvType|get_tv_offset", "pal_50hz"),
    (r"unlock|congrat", "unlocks"),
    (r"circuit", "circuit"),
    (r"cheat", "cheats"),
    (r"highscore|name_entry|hiscore|record", "results_hiscore"),
    (r"pause", "pause"),
    (r"camera|cam_", "camera"),
    (r"music|song|\bseq|snd_|sfx|voice|speech", "music"),
    (r"car_select|carsel|paint|color|tire|rim|horn|setup", "car_setup"),
    (r"mirror|backward|reverse", "backward_mirror"),
    (r"expansion|osGetMemSize|mem_size|8mb", "expansion_pak"),
    (r"cont|Cont|controller", "controller_absent"),
    (r"drone|ai_|catchup", "ai_difficulty"),
]


def feature_for(text, sub):
    for pat, feat in FEATURE_RULES:
        if re.search(pat, text):
            return feat
    return {"audio": "music", "frontend": "frontend_menus", "battle": "battle", "physics": "physics_ai",
            "ai": "physics_ai", "track": "track_world", "render": "track_world", "objects": "track_world",
            "camera": "camera", "hud": "hud_race", "modes": "ghost_race", "race": "race_1p",
            "libultra": "boot", "memory_res": "race_load", "game_loop": "boot", "input": "controller_absent",
            "multiplayer": "multiplayer_4p", "effects": "track_world"}.get(sub, "unknown")


def main():
    g = json.load(open(G.OUT / "graph.json"))
    nodes, edges, drefs, dd = g["nodes"], g["edges"], g["drefs"], g["dd"]
    names = load_names()
    for k, n in nodes.items():
        names[("fn", n["addr"])] = n["name"]
    inv = {}
    for r in csv.DictReader(open(ROOT / "tools/plan/inventory/functions.csv")):
        inv["%s:%s" % (r["image"], r["addr"])] = r
    levels = {}
    for r in csv.DictReader(open(ROOT / "tools/coverage/data/levels.tsv"), delimiter="\t"):
        levels["%s:%s" % (r["image"], r["addr"])] = r
    ent_calls = entered_set(nodes)
    entered = {k for k, v in ent_calls.items() if v > 0}
    # gap code (opaque runs, not in the inventory): entered if the function before it was
    # entered and it is reached by fall-through, or if any entered function calls into it
    for k, n in nodes.items():
        if n.get("gap"):
            if any(e[1] == k and e[0] in entered for e in edges):
                entered.add(k)
    never = sorted(k for k in levels if k not in entered and k in nodes)

    # images for guard extraction
    imgs = G.B.load_images()
    dis_cache = {}

    def dis(k):
        if k not in dis_cache:
            n = nodes[k]
            b = G.image_bytes(imgs, n["image"], n["addr"], n["end"])
            words = [int.from_bytes(b[i:i + 4], "big") for i in range(0, len(b) - 3, 4)]
            D = Dis(G.decode(words, n["addr"]), names, n["name"])
            D.data = [(lo, G.image_bytes(imgs, img, lo, hi)) for img, lo, hi in G.DATA if img == n["image"]]
            dis_cache[k] = D
        return dis_cache[k]

    # ---- thread entries / exception (counter blind spot) --------------------------------
    blind = {}
    for s, d, kind, pc in edges:
        if kind != "cptr":
            continue
        D = dis(s)
        i = D.idx.get(pc)
        if i is None:
            continue
        for j in range(i, min(len(D.ins), i + 16)):
            x = D.ins[j]
            if x["k"] == "jr" and x["rs"] != 31:
                blind[d] = ("indirect jump (jr) target loaded by %s @%s" % (nodes[s]["name"], hx(pc)), s)
                break
            if x["k"] == "jal":
                if x["t"] == OSCREATETHREAD:
                    blind[d] = ("thread entry passed to osCreateThread by %s @%s" % (nodes[s]["name"], hx(pc)), s)
                break
    # IPL3 jumps to the entrypoint; osInitialize copies the exception preamble to the vectors
    blind["static:0x80000400"] = ("entrypoint (IPL3 jumps here)", None)
    blind["static:0x8000C980"] = ("exception handler (vector preamble copied by osInitialize)", None)
    # a thread runs only if its creator runs: fixpoint from entered code
    live = set(entered)
    changed = True
    while changed:
        changed = False
        for d, (why, s) in blind.items():
            if d not in live and (s is None or s in live):
                live.add(d)
                changed = True
    blind = {d: v[0] + ("" if d in live else " (creator never runs)") for d, v in blind.items()}
    entered = live   # effective: counted entries + thread entries / vectors that must run
    for k, n in nodes.items():
        if n.get("gap") and any(e[1] == k and e[0] in entered for e in edges):
            entered.add(k)
    # ---- data table holders --------------------------------------------------------------
    dconsts = {int(a, 16): v for a, v in g["dconsts"].items()}
    dd_by_target = collections.defaultdict(list)
    for img, loc, img2, w in dd:
        dd_by_target[img2].append((w, img, loc))
    labels_by_img = collections.defaultdict(list)
    for a, refs in dconsts.items():
        for img in G.image_of(a, refs[0][0].split(":")[0]):
            labels_by_img[img].append(a)
    for v in labels_by_img.values():
        v.sort()

    def holders_of(img, loc, depth=0, window=0x800):
        """(label, code holder keys, path) for a data location"""
        import bisect
        L = labels_by_img.get(img, [])
        i = bisect.bisect_right(L, loc) - 1
        if i >= 0 and loc - L[i] <= window:
            lab = L[i]
            hs = sorted({r[0] for r in dconsts[lab] if img in G.image_of(lab, r[0].split(":")[0])})
            if hs:
                return lab, hs, "label %s+0x%X" % (hx(lab), loc - lab)
        if depth < 2:
            # a data word pointing into [loc-window, loc] (struct/table pointer)
            best = None
            for w, img0, loc0 in dd_by_target.get(img, []):
                if loc - window <= w <= loc and (best is None or w > best[0]):
                    best = (w, img0, loc0)
            if best:
                r = holders_of(best[1], best[2], depth + 1)
                if r[1]:
                    return best[0], r[1], "ptr@%s -> %s+0x%X ; %s" % (hx(best[2]), hx(best[0]), loc - best[0], r[2])
        if window < 0x4000 and depth == 0:
            r = holders_of(img, loc, 2, 0x4000)
            if r[1]:
                return r[0], r[1], "far " + r[2]
        return None, [], "no code reference to the table found"

    # ---- incoming references per node -----------------------------------------------------
    inc = collections.defaultdict(list)   # dst -> [(src, kind, pc, extra)]
    for s, d, kind, pc in edges:
        if s != d:
            inc[d].append((s, kind, pc, ""))
    for r in drefs:
        lab, hs, path = holders_of(r["loc_image"], r["loc"])
        if hs:
            for h in hs:
                inc[r["dst"]].append((h, "data", r["loc"], "%s (%s)" % (path, r["loc_image"])))
        else:
            inc[r["dst"]].append((None, "data", r["loc"], "%s (%s)" % (path, r["loc_image"])))
    for a, b in g["falls"]:
        inc[b].append((a, "fall", nodes[a]["end"] - 4, ""))

    # ---- overlay-ambiguous calls: from static/game code into 0x8038A400.. resolves to both
    def ovl_ambiguous(s, d):
        if not (nodes[s]["image"] in ("static", "game") and nodes[d]["image"] in ("ovl1", "ovl2")):
            return False
        other = "ovl2" if nodes[d]["image"] == "ovl1" else "ovl1"
        return "%s:%s" % (other, d.split(":")[1]) in nodes   # both overlays have a function here

    # ---- classify roots (direct reference from entered code) ------------------------------
    cls, evid, cond, feat, root_of = {}, {}, {}, {}, {}
    neverset = set(never)
    cond_groups = collections.defaultdict(lambda: {"roots": set(), "desc": "", "caller": "", "site": []})
    for k in never:
        n = nodes[k]
        refs = inc.get(k, [])
        fb = [r for r in refs if r[1] in ("bout", "fall") and r[0]]
        if fb:
            src = fb[0][0]
            cls[k] = "f"
            evid[k] = "%s from %s %s @%s%s" % ("branch" if fb[0][1] == "bout" else "fall-through",
                                              nodes[src]["name"], src.split(":")[1], hx(fb[0][2]),
                                              " (source entered)" if src in entered else
                                              " (source never entered)")
            cond[k] = "inventory split: not a separate entry"
            continue
        if k in blind:
            cls[k] = "f"
            evid[k] = blind[k] + "; the jump counter cannot see thread starts (docs/079 sec. 3.2)"
            cond[k] = "counter blind spot (runs at boot)"
            continue
        direct = [r for r in refs if r[0] in entered and r[1] in ("call", "tail")]
        if direct:
            amb = [r for r in direct if ovl_ambiguous(r[0], k)]
            real = [r for r in direct if not ovl_ambiguous(r[0], k)]
            use = real or amb
            parts, gdesc = [], []
            for s, kind, pc, _ in use[:3]:
                D = dis(s)
                gs = D.guards(pc)
                gtxt = " AND/OR ".join(D.describe(b, p) for b, p in gs[:2]) if gs else "no guard in caller (entry block)"
                parts.append("%s %s %s@%s guard: %s" % (kind, nodes[s]["name"], s.split(":")[1], hx(pc), gtxt))
                gdesc.append((s, pc, gs[0] if gs else None, gtxt))
            cls[k] = "c"
            if not real:
                parts.append("NOTE overlay-ambiguous: caller in %s jumps to 0x8038xxxx; the other overlay's function at this address was the one loaded" % nodes[use[0][0]]["image"])
            evid[k] = " | ".join(parts)
            s, pc, gb, gtxt = gdesc[0]
            if gb and gb[0] is None:
                key = "%s@%s" % (s, gb[1].split(" of jump table ")[1].split(" ")[0] + ":" + gb[1].split(": case ")[1].split(" ")[0])
            else:
                key = "%s@%s" % (s, hx(gb[0]["pc"])) if gb else "%s@%s" % (s, hx(pc))
            if not real:
                key = "ovl-ambiguous:" + key
            cond[k] = gtxt if real else "other overlay loaded (address shared by ovl1/ovl2)"
            cg = cond_groups[key]
            cg["roots"].add(k); cg["desc"] = cond[k]; cg["caller"] = s; cg["site"].append(hx(pc))
            root_of[k] = (key, k)
            continue
        ptr = [r for r in refs if r[0] in entered and r[1] in ("cptr", "data")]
        if ptr:
            parts = []
            for s, kind, pc, extra in ptr[:3]:
                if kind == "cptr":
                    parts.append("address constant in %s %s @%s" % (nodes[s]["name"], s.split(":")[1], hx(pc)))
                else:
                    parts.append("data word @%s %s, table used by %s %s" % (hx(pc), extra, nodes[s]["name"], s.split(":")[1]))
            cls[k] = "d"
            evid[k] = " | ".join(parts)
            s, kind, pc, extra = ptr[0]
            key = "%s:%s" % ("ptr" if kind == "cptr" else "table", (extra.split(" ")[1] if kind == "data" and extra.startswith("label") else hx(pc)))
            key = "%s<-%s" % (key, s)
            cond[k] = "selected through %s held by %s" % ("function pointer" if kind == "cptr" else "table entry", nodes[s]["name"])
            cg = cond_groups[key]
            cg["roots"].add(k); cg["desc"] = cond[k]; cg["caller"] = s; cg["site"].append(hx(pc))
            root_of[k] = (key, k)
            continue
        unres = [r for r in refs if r[0] is None]
        if unres and not [r for r in refs if r[0]]:
            cls[k] = "d"
            evid[k] = "data word @%s %s (no code reference to the table found: table reached through a runtime pointer)" % (hx(unres[0][2]), unres[0][3])
            cond[k] = "table entry; table holder unknown"
            key = "table-unresolved:%s" % hx(unres[0][2] & ~0xFF)
            cg = cond_groups[key]
            cg["roots"].add(k); cg["desc"] = cond[k]; cg["caller"] = ""; cg["site"].append(hx(unres[0][2]))
            root_of[k] = (key, k)
    # ---- transitive: never-entered reachable from a root through never-entered edges -----
    out_e = collections.defaultdict(set)
    for d, refs in inc.items():
        for s, kind, pc, _ in refs:
            if s and s in neverset and d in neverset:
                out_e[s].add(d)
    order = sorted(root_of, key=lambda k: 0)
    from collections import deque
    q = deque(root_of)
    while q:
        v = q.popleft()
        for w in sorted(out_e[v]):
            if w not in cls and w not in root_of:
                root_of[w] = (root_of[v][0], v)
                q.append(w)
    for k in never:
        if k in cls:
            continue
        if k in root_of:
            key, via = root_of[k]
            rk = [r for r in cond_groups[key]["roots"]][0]
            # find the actual root by walking via chain
            chain, v = [], k
            while v in root_of and root_of[v][1] != v and len(chain) < 20:
                v = root_of[v][1]
                chain.append(v)
            root = v
            cls[k] = cls[root] + "*"
            evid[k] = "reached from %s %s (%s) via %s" % (nodes[root]["name"], root.split(":")[1], cls[root],
                                                       " <- ".join(nodes[c]["name"] for c in chain[:4]))
            cond[k] = cond[root]
            cond_groups[key]["roots"]  # touch
            cond_groups[key].setdefault("trans", set()).add(k)
    # ---- unreachable: library / dead cluster / no reference -------------------------------
    # cluster roots: never-entered unreachable nodes with no incoming reference from a node
    # outside their own strongly connected set (approximate: no refs at all, or only self-loop)
    unre = [k for k in never if k not in cls]
    unset = set(unre)
    for k in unre:
        n = nodes[k]
        refs = [r for r in inc.get(k, []) if r[0]]
        lib = (n["subsystem"] in LIB_SUBS) or (n["image"] == "static" and MUSYX[0] <= n["addr"] < MUSYX[1]) \
            or (n["image"] == "static" and n["subsystem"] in ("audio", "unknown"))
        if not refs:
            base = "a"
            evid[k] = "no jal/j target, no lui-pair constant, no data word equals its address"
        else:
            base = "b"
            evid[k] = "referenced only by never-entered unreachable code: " + ", ".join(
                "%s %s(%s)" % (r[1], nodes[r[0]]["name"], r[0].split(":")[1]) for r in refs[:4])
        cls[k] = "e" if lib else base
        if lib:
            evid[k] = ("library, %s; " % ("no reference" if base == "a" else "only dead callers")) + evid[k]
        cond[k] = "-"
    # roots of dead clusters
    rev = collections.defaultdict(set)
    for d, refs in inc.items():
        for s, kind, pc, _ in refs:
            if s and d in unset and s in unset:
                rev[d].add(s)
    def cluster_roots(k):
        seen, todo, roots = set(), [k], set()
        while todo:
            v = todo.pop()
            if v in seen:
                continue
            seen.add(v)
            if not rev[v] - {v}:
                roots.add(v)
            todo.extend(rev[v])
        if not roots:
            roots = {min(seen)}
        return sorted(roots)
    for k in unre:
        if cls[k] in ("b", "e") and rev[k]:
            rs = cluster_roots(k)
            evid[k] += "; cluster root(s): " + ", ".join("%s %s" % (nodes[r]["name"], r.split(":")[1]) for r in rs[:4])
            root_of[k] = ("dead", rs[0])
    # ---- features -----------------------------------------------------------------------
    for k in never:
        n = nodes[k]
        text = n["name"] + " " + evid.get(k, "") + " " + cond.get(k, "")
        feat[k] = feature_for(text, n["subsystem"])
    OVERRIDES = json.load(open(HERE / "overrides.json")) if (HERE / "overrides.json").exists() else {}
    def ov_for(key):
        G = OVERRIDES.get("groups", {})
        if key in G:
            return G[key]
        for gk, ov in G.items():
            if gk.endswith("*") and key.startswith(gk[:-1]):
                return ov
        return None
    cond_id = {}
    for key, cg in cond_groups.items():
        ov = ov_for(key)
        if not ov:
            continue
        cg["cond_id"] = ov.get("cond_id", key)
        for k in list(cg.get("roots", set())) + list(cg.get("trans", set())):
            feat[k] = ov["feature"]
            cond[k] = ov.get("condition", cond[k]) + " [" + ov.get("cond_id", "") + "]"
    for fk, ov in OVERRIDES.get("functions", {}).items():
        if fk in cls:
            if "feature" in ov:
                feat[fk] = ov["feature"]
            if "note" in ov:
                evid[fk] += " ; NOTE " + ov["note"]
            if "class" in ov:
                cls[fk] = ov["class"]
    # ---- suggested action ---------------------------------------------------------------
    def action(k):
        c = cls[k].rstrip("*")
        lvl = levels[k]["class"]
        heavy = lvl in ("V3", "V2", "LANE", "V1")
        if c == "f":
            return "fix inventory boundary / count as entered" if "split" in cond[k] else "count as entered (blind spot); verify with exec counter"
        if c in ("a", "b"):
            return "deprioritise; keep ROM fallback" + ("; port effort likely wasted (%s)" % lvl if heavy else "")
        if c == "e":
            return "no port needed (unused library)" + ("; port effort likely wasted (%s)" % lvl if heavy else "")
        if c == "c":
            return "design a session for: %s" % feat[k]
        return "drive the selecting state/index (%s)" % feat[k]
    with open(HERE / "classify.tsv", "w") as f:
        f.write("# docs/083: never-entered inventory functions, classified (tools/coverage/deadcode/classify.py)\n")
        f.write("addr\timage\tname\tsubsystem\tlevel\tclass\tevidence\tfeature\tcondition\tsuggested_action\n")
        for k in never:
            n = nodes[k]
            f.write("\t".join([hx(n["addr"]), n["image"], n["name"], n["subsystem"], levels[k]["class"],
                               cls[k], evid[k].replace("\t", " "), feat[k], cond[k].replace("\t", " "),
                               action(k)]) + "\n")
    # condition groups ranked
    groups = []
    for key, cg in cond_groups.items():
        allk = set(cg["roots"]) | set(cg.get("trans", set()))
        groups.append({"key": key, "caller": cg["caller"], "caller_name": nodes[cg["caller"]]["name"] if cg["caller"] else "",
                       "caller_entered": cg["caller"] in entered, "condition": cg["desc"],
                       "roots": sorted(cg["roots"]), "unlocks": len(allk),
                       "functions": sorted(allk), "features": collections.Counter(feat[x] for x in allk).most_common(3),
                       "sites": cg["site"][:5]})
    groups.sort(key=lambda x: -x["unlocks"])
    # aggregate sites into unscripted conditions (cond_id from overrides; else caller + guard)
    agg = collections.OrderedDict()
    for key, cg in cond_groups.items():
        cid = cg.get("cond_id")
        if not cid:
            c0 = sorted(cg["roots"])[0]
            sub = nodes[c0]["subsystem"]
            if nodes[c0]["image"] == "static" and MUSYX[0] <= nodes[c0]["addr"] < 0x80027DD0:
                cid = "MusyX-internal state never reached (library)"
            else:
                cid = "%s: %s" % (nodes[cg["caller"]]["name"] if cg["caller"] else key, cg["desc"][:100])
        a = agg.setdefault(cid, {"cond_id": cid, "functions": set(), "sites": [], "features": collections.Counter()})
        a["functions"] |= set(cg["roots"]) | set(cg.get("trans", set()))
        a["sites"].append(key)
    ranked = []
    for a in agg.values():
        a["features"] = collections.Counter(feat[x] for x in a["functions"]).most_common(2)
        a["n"] = len(a["functions"])
        a["functions"] = sorted(a["functions"])
        ranked.append(a)
    ranked.sort(key=lambda a: -a["n"])
    json.dump(ranked, open(HERE / "conditions_ranked.json", "w"), indent=1)
    json.dump(groups, open(G.OUT / "conditions.json", "w"), indent=1)
    c = collections.Counter(cls[k] for k in never)
    print("never entered:", len(never), dict(sorted(c.items())))
    print("condition groups:", len(groups))
    for gr in groups[:40]:
        print("%4d  %-40s %s  %s" % (gr["unlocks"], gr["key"][:40], gr["caller_name"], gr["condition"][:150]))


if __name__ == "__main__":
    main()
