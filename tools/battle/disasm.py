#!/usr/bin/env python3
"""Annotated MIPS disassembly for ovl2 (image B) and main-code callees.

usage:
  disasm.py fn <addr|name> [--rdram dump.bin]   one function (ovl2 boundaries from
                                                 extents.json; main from rom_symbols.json)
  disasm.py all > ovl2.s                         every ovl2 function
  disasm.py callers <addr> --rdram dump.bin      jal sites in main + ovl2 that target addr
Annotations: jal target names, lui/addiu|lw|sw %hi/%lo pairs -> absolute address,
string literals inside the image, float constants loaded via lui+mtc1.
The --rdram dump must be DE-SWAPPED (big-endian, e.g. /tmp/m64ctl/rdram_race2_true.bin).
"""
import json, struct, sys, os
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
DEC = os.path.join(REPO, "SFRush2049-decomp")
IMG = os.path.join(REPO, "gamecore", "battle", "fixtures", "ovl2_image.bin")
BASE = 0x8038A400
DEFAULT_RDRAM = "/tmp/m64ctl/rdram_race2_true.bin"

md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN)

def load_syms():
    ext = json.load(open(os.path.join(DEC, "asm/us/ovl_b/extents.json")))
    ovl = [(int(f["address"], 16), f["size"], f["name"]) for f in ext["functions"]]
    names = {}
    sym = json.load(open(os.path.join(DEC, "asm/us/ovl_b/symbols.json")))["symbols"]
    for k, v in sym.items():
        names[int(v, 16)] = k
    main = []
    for sec in json.load(open(os.path.join(DEC, "data/rom_symbols.json"))):
        if sec["name"] in ("main", "boot"):
            for f in sec["functions"]:
                main.append((f["vram"], f["size"], f["name"]))
                names.setdefault(f["vram"], f["name"])
    for a, s, n in ovl:
        names[a] = n
    return ovl, main, names

class Mem:
    def __init__(self, rdram=None):
        self.img = open(IMG, "rb").read()
        self.rd = open(rdram, "rb").read() if rdram and os.path.exists(rdram) else None
    def read(self, addr, n):
        if BASE <= addr < BASE + len(self.img):
            o = addr - BASE
            return self.img[o:o + n]
        if self.rd is not None:
            o = addr & 0x7FFFFF
            return self.rd[o:o + n]
        return None
    def cstr(self, addr):
        b = self.read(addr, 64)
        if not b: return None
        s = b.split(b"\0")[0]
        if 3 <= len(s) < 64 and all(32 <= c < 127 for c in s):
            return s.decode()
        return None

def disasm(addr, size, mem, names, out=sys.stdout):
    code = mem.read(addr, size)
    hi = {}
    hi_full = set()
    for ins in md.disasm(code, addr):
        w = struct.unpack(">I", code[ins.address - addr:ins.address - addr + 4])[0]
        note = ""
        ops = ins.op_str
        m = ins.mnemonic
        if m == "lui":
            r, imm = ops.split(", ")
            hi[r] = int(imm, 0) << 16
            hi_full.discard(r)
            v = hi[r]
            f = struct.unpack(">f", struct.pack(">I", v & 0xFFFFFFFF))[0]
            note = "hi=0x%08X (f=%g)" % (v & 0xFFFFFFFF, f)
        elif m in ("jal", "j"):
            t = int(ops, 0)
            note = names.get(t, "")
        else:
            parts = ops.replace("(", ", ").replace(")", "").split(", ")
            if len(parts) >= 2:
                base = parts[-1] if "(" in ops else (parts[1] if m in ("addiu", "ori") else None)
                if base in hi:
                    try:
                        imm = int(parts[-2] if "(" in ops else parts[2], 0)
                    except (ValueError, IndexError):
                        imm = None
                    if imm is not None:
                        if base in hi_full and m in ("addiu", "ori"):
                            imm = None
                    if imm is not None:
                        if m == "ori":
                            a = hi[base] | (imm & 0xFFFF)
                        else:
                            a = (hi[base] + (imm if imm < 0x8000 else imm - 0x10000)) & 0xFFFFFFFF
                        note = "-> 0x%08X" % a
                        nm = names.get(a)
                        if nm: note += " " + nm
                        s = mem.cstr(a)
                        if s: note += ' "%s"' % s
                        if m in ("lwc1",) or (m == "lw"):
                            b = mem.read(a, 4)
                            if b and len(b) == 4:
                                fv = struct.unpack(">f", b)[0]
                                note += " [=0x%08X f=%g]" % (struct.unpack(">I", b)[0], fv)
        # register-write tracking for %hi/%lo annotation
        if m != "lui":
            regs = ops.split(", ")
            dst = regs[0] if regs and regs[0].startswith("$") else None
            stores = ("sw", "sh", "sb", "swc1", "sdc1", "sd", "swl", "swr")
            if dst and m not in stores and not m.startswith("b") and m not in ("jr", "j", "jal", "mtc1", "ctc1", "dmtc1") and not dst.startswith("$f"):
                if m in ("addiu", "ori") and len(regs) == 3 and regs[1] in hi and note.startswith("-> "):
                    hi[dst] = int(note.split()[1], 16)
                    hi_full.add(dst)
                else:
                    hi.pop(dst, None); hi_full.discard(dst)
        lbl = names.get(ins.address)
        if lbl and ins.address != addr:
            out.write("%s:\n" % lbl)
        out.write("  %08X: %08X  %-8s %-28s %s\n" % (ins.address, w, m, ops, ("; " + note) if note else ""))

def find_fn(key, ovl, main, names):
    if key.startswith("func_"): key = key[5:]
    if key.startswith("0x") or all(c in "0123456789abcdefABCDEF" for c in key):
        a = int(key, 16)
    else:
        a = [k for k, v in names.items() if v == key][0]
    for fa, fs, fn in ovl + main:
        if fa == a: return fa, fs, fn
    raise SystemExit("unknown function %s" % key)

def main_():
    args = sys.argv[1:]
    rd = DEFAULT_RDRAM
    if "--rdram" in args:
        i = args.index("--rdram"); rd = args[i + 1]; del args[i:i + 2]
    ovl, mainf, names = load_syms()
    mem = Mem(rd)
    if args[0] == "fn":
        a, s, n = find_fn(args[1], ovl, mainf, names)
        print("%s: ; 0x%08X size %d" % (n, a, s))
        disasm(a, s, mem, names)
    elif args[0] == "all":
        for a, s, n in ovl:
            print("\n%s: ; 0x%08X size %d" % (n, a, s))
            disasm(a, s, mem, names)
    elif args[0] == "jt":
        a = int(args[1], 16)
        for i in range(int(args[2])):
            print(i, "0x%08X" % struct.unpack(">I", mem.read(a + 4 * i, 4))[0])
    elif args[0] == "callers":
        t = int(args[1], 16)
        jal = 0x0C000000 | ((t >> 2) & 0x3FFFFFF)
        for a, s, n in mainf + ovl:
            code = mem.read(a, s)
            if not code: continue
            for o in range(0, len(code) - 3, 4):
                if struct.unpack(">I", code[o:o + 4])[0] == jal:
                    print("0x%08X in %s" % (a + o, n))

if __name__ == "__main__":
    main_()

