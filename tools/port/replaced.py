#!/usr/bin/env python3
"""REPLACED rows (docs/056 sec. 9, owner decision 2026-11-13).

PLATFORM (libultra) and NATIVE (libgcc) functions are ROM code the host app replaces, so the ROM body never
runs in the app and cannot be compared to the ROM. Such a function counts as done (class REPLACED, never V3)
only when (1) its host replacement is named and (2) a gate exercises that replacement. A row with no named
replacement, or one whose replacement no gate runs, stays not done.

How a row is decided (mechanical, regenerate with `python3 tools/port/replaced.py`):
  direct      the function's name or ROM address appears in a platform-layer source file (PLATFORM_FILES
              below: the boot/OS layer, the shims, the input layer, the app bridge). The file is the
              replacement; its gate is GATE[file]. The ROM address wins over the name: the symbol names of
              this libultra are partly scrambled (docs/060, docs/111: e.g. the inventory's osMotorStop
              0x8000A2F0 is osPfsRepairId), so a file naming the address is the replacement, and the name
              is used only when no file names the address.
  doc         as direct, but the only mention is the doc comment on the host code implementing it
              (e.g. `/* __osViSwapContext 0x8000C670, mirror part: ... */` above the replacement); listed
              separately so an audit can read each one.
  via         no platform file names it, but every ROM caller of it (jal sites, recursively) is itself a
              REPLACED row: it is internal to a replaced library routine and never called on its own.
  native      libgcc helpers (64-bit integer / float conversion): replaced by the host C compiler's native
              operations in every port; gate run_all (every oracle comparison runs ported code through them).
  boot        (docs/127 sec. 2, owner decision 2026-11-15) production's dispatch table (tools/coverage/data/
              shipped_ports.tsv, written by tools/gate/shipped.sh from the running runner and app) resolves the
              address to a boot-layer OS / libultra / pak entry (boot_os.c boot_os_entries, boot_libultra.c
              boot_libultra_entries, boot_pfs.c boot_pfs_entries) in front of a shim-table entry or a registry port
              that has an evidence row. Neither credited implementation runs in the game, so the function is
              REPLACED by that boot file (the replacement), gate GATE[file]. Checked first: it beats every other
              claim on the address (tools/coverage/reachmap.py).
  -           none of the above: stays not done (reason column says why).
A mention inside a game port (gamecore/wave2/*, gamecore/frontend/*) is a CALL, not a replacement, and does not
count. The gate link is per file (the gate runs the file), not per line.

Output: tools/port/data/replaced.tsv  (image, addr, name, status, replacement, gate, reason)
"""
import csv
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.dirname(__file__))
LEVELS = os.path.join(ROOT, 'tools/coverage/data/levels.tsv')
OUT = os.path.join(ROOT, 'tools/port/data/replaced.tsv')

MODES = 'modes (tools/playable/run --modes: power-on boot through every game mode)'
PAK = 'pak (tools/gate/pak.sh: library selftest at the ROM addresses + the game booted with accessories)'
GATE = {
    'gamecore/boot/boot_os.c': MODES,
    'gamecore/boot/boot_libultra.c': MODES,
    'gamecore/boot/boot_sched.c': MODES,
    'gamecore/boot/boot_spine.c': MODES,
    'gamecore/boot/boot_vi.c': MODES,
    'gamecore/boot/boot_res.c': MODES + '; norom',
    'gamecore/core/os_shim.c': MODES,
    'gamecore/core/core.h': MODES,
    'gamecore/input/input.c': 'keys (tools/gate playable keys)',
    'gamecore/ported/shims/shims.c': 'run_all (shim oracle tests)',
    'gamecore/ported/shims/pp_shims.h': 'run_all (shim oracle tests)',
    'Rush2049-Mac/Sources/GameCoreBridge/gcb.c': 'selftest (tools/gate/app_selftest.sh)',
    # docs/111: the Controller Pak / Rumble Pak libultra (boot_pfs.c) and the accessory (boot_pak.c) only run
    # with an accessory inserted, which the modes gate never does: their gate is the pak gate
    'gamecore/boot/boot_pfs.c': PAK,
    'gamecore/boot/boot_pak.c': PAK,
}
PLATFORM_FILES = list(GATE)
SHIMGEN = 'gamecore/ported/shims/gen/'


INV = os.path.join(ROOT, 'tools/plan/inventory/functions.csv')
SHIPPED_PORTS = os.path.join(ROOT, 'tools/coverage/data/shipped_ports.tsv')
EVIDENCE = os.path.join(ROOT, 'tools/coverage/data/evidence.tsv')
BOOT_LAYER = ('gamecore/boot/boot_os.c', 'gamecore/boot/boot_libultra.c', 'gamecore/boot/boot_pfs.c')


def boot_front():
    """{addr: (file, entry name, what it is in front of)}: main-image addresses every production ports list resolves to
    a boot-layer entry (BOOT_LAYER, its *_entries table) while a shim-table entry or an evidenced registry port exists
    for the same address (docs/127 sec. 2)"""
    if not os.path.exists(SHIPPED_PORTS):
        print('replaced.py: WARNING %s missing (tools/gate/shipped.sh): no boot rows' % os.path.relpath(SHIPPED_PORTS, ROOT))
        return {}
    st = open(os.path.join(ROOT, 'gamecore/ported/shims/shims.c'), errors='ignore').read()
    i = st.find('const PPShim pp_shim_table[] = {')
    shims = {int(x, 16) for x in re.findall(r'0x(8[0-9A-Fa-f]{7})', st[i:st.find('};', i)])} if i >= 0 else set()
    ev = {}
    if os.path.exists(EVIDENCE):
        for r in csv.DictReader(open(EVIDENCE), delimiter='\t'):
            if r['addr']:
                ev.setdefault(int(r['addr'], 16), '%s:%s' % (r['part'], r['name']))
    pat = re.compile(r'^(\S+) (\S+) \((%s) (boot_\w+_entries)\)$' % '|'.join(re.escape(f) for f in BOOT_LAYER))
    out = {}
    for r in csv.DictReader((l for l in open(SHIPPED_PORTS) if not l.startswith('#')), delimiter='\t'):
        if r['image'] != 'main':
            continue
        lists = [c for c in r if c not in ('addr', 'image', 'same')]
        ms = [pat.match(r[c] or '') for c in lists]
        if not ms or not all(ms) or len({(m.group(2), m.group(3), m.group(4)) for m in ms}) != 1:
            continue
        a = int(r['addr'], 16)
        if a in shims or a in ev:
            out[a] = (ms[0].group(3), '%s (%s)' % (ms[0].group(2), ms[0].group(4)),
                      'the shim-table entry' if a in shims else 'the registry port %s' % ev[a])
    return out


# Batch 15 (docs/106 sec. 3): static-image ROM code outside libultra / libgcc that the host also replaces:
#  - the two cartridge-read decompressor endpoints: inflate_rom 0x80006814 and the LZSS decoder 0x80004AFC are
#    host endpoints in boot_spine.c that serve the decoded bytes from the resources folder (owner rule
#    2026-11-09: no ROM, every cartridge read served from a named resource), with the ROM's globals and heap
#    calls. NOT the DEFLATE internals they call: inflate_entry_alt 0x8000697C (RAM source) is called by the
#    saved-ghost loader 0x800CBE08, so huft_build / inflate_* run on live data and need a real port;
#  - host thread / FPU policy: osYieldThread 0x80010110 (host threads, boot_os.c) and __setfpcsr 0x800049F0
#    (the FCSR write; the runtime models the FPU rounding / trap state, boot_spine.c), docs/096 sec. 4;
#  - __write_exponent 0x80004878: printf internal, ported inside the sprintf / fcvt shim
#    (gamecore/ported/shims/gen/fcvt.c, shim oracle tests).
EXTRA = {0x80006814, 0x80004AFC, 0x80010110, 0x800049F0, 0x80004878}


def load_rows():
    """every libultra / libgcc function of the inventory (subsystem, so the result never depends on a previous run),
    plus EXTRA (batch 15)"""
    sub = {(r['image'], int(r['addr'], 16)): r['subsystem'] for r in csv.DictReader(open(INV))}
    rows = []
    for r in csv.DictReader(open(LEVELS), delimiter='\t'):
        a = int(r['addr'], 16)
        s = sub.get((r['image'], a))
        extra = r['image'] == 'static' and a in EXTRA
        boot = r['image'] == 'static' and a in BOOTF
        if s == 'libgcc' or r['class'] in ('PLATFORM', 'NATIVE', 'REPLACED') or extra or boot:
            r['subsystem'] = s
            rows.append(r)
    return rows


def platform_text():
    t = {}
    for p in PLATFORM_FILES:
        fp = os.path.join(ROOT, p)
        if os.path.exists(fp):
            t[p] = open(fp, errors='ignore').read()
    d = os.path.join(ROOT, SHIMGEN)
    if os.path.isdir(d):
        for f in sorted(os.listdir(d)):
            if f.endswith('.c'):
                t[SHIMGEN + f] = open(os.path.join(d, f), errors='ignore').read()
    return t


def gate_of(p):
    return GATE.get(p) or ('run_all (shim oracle tests)' if p.startswith(SHIMGEN) else '')


BOOTF = {}


def main():
    import empty
    BOOTF.update(boot_front())
    rows = load_rows()
    txt = platform_text()
    by_addr = {int(r['addr'], 16): r for r in rows}
    st = {}
    for r in rows:
        a, n = int(r['addr'], 16), r['name']
        if a in BOOTF and r['image'] == 'static':
            f, ent, front = BOOTF[a]
            st[a] = ('boot', f, gate_of(f), 'production runs the boot-layer entry %s in front of %s (shipped_ports.tsv, '
                     'docs/127 sec. 2)' % (ent, front))
            continue
        if r['subsystem'] == 'libgcc':
            st[a] = ('native', 'host C compiler native 64-bit / float conversion ops', 'run_all (every oracle comparison)', '')
            continue
        apat = re.compile(r'%08X' % a, re.I)
        pat = apat
        hits = [p for p, t in txt.items() if apat.search(t)]
        if not hits:
            pat = re.compile(r'\b%s\b|%08X' % (re.escape(n), a), re.I)
            hits = [p for p, t in txt.items() if pat.search(t)]
        if hits:
            p = hits[0]
            code = any(pat.search(l) and not re.match(r'\s*(/?\*|//)', l) for h in hits for l in txt[h].split('\n'))
            st[a] = ('direct' if code else 'doc', p + ('' if len(hits) == 1 else ' (+%d)' % (len(hits) - 1)), gate_of(p), '')
    sites, _ = empty.call_sites()
    changed = True
    while changed:                                   # 'via': every caller is a REPLACED library routine
        changed = False
        for r in rows:
            a = int(r['addr'], 16)
            if a in st:
                continue
            callers = set()
            for im, pc, kind in sites.get(a, []):
                c = empty.containing(pc)
                callers.add(c)
            if callers and all(c in st for c in callers):
                names = sorted(by_addr[c]['name'] for c in callers)
                st[a] = ('via', 'inside ' + ', '.join(names), st[sorted(callers)[0]][2], '')
                changed = True
    out = []
    for r in rows:
        a = int(r['addr'], 16)
        if a in st:
            s, rep, gate, why = st[a]
        else:
            callers = sorted({empty.containing(pc) for im, pc, k in sites.get(a, [])} - {None})
            cn = [by_addr[c]['name'] if c in by_addr else '0x%08X' % c for c in callers]
            why = ('no host replacement named in the platform layer; ROM callers: ' + ', '.join(cn[:6])) if cn \
                else 'no host replacement named in the platform layer and no ROM call site'
            s, rep, gate = '-', '', ''
        out.append((r['image'], r['addr'], r['name'], 'REPLACED' if gate else '-', s if gate else '-', rep, gate, why))
    with open(OUT, 'w') as f:
        f.write('# GENERATED by tools/port/replaced.py (docs/056 sec. 9: REPLACED = PLATFORM/NATIVE with a named host '
                'replacement that a gate exercises; see the module docstring)\n')
        f.write('image\taddr\tname\tstatus\thow\treplacement\tgate\treason\n')
        for o in out:
            f.write('\t'.join(o) + '\n')
    n = sum(1 for o in out if o[3] == 'REPLACED')
    print('replaced.tsv: %d rows, REPLACED %d (boot %d), not done %d' % (len(out), n, sum(1 for o in out if o[4] == 'boot'),
                                                                      len(out) - n))


if __name__ == '__main__':
    main()
