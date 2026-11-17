#!/usr/bin/env python3
"""lane_evidence.py — evidence of the hand-port lanes that tools/port/report.py does not count.
Used by reachmap.py; run alone to rewrite data/lane_evidence.tsv.

Sources:
  1. production adapter registries game/*/*_adapters.c (every `"name", 0xADDRu`
     PPPortInfo / HI() entry) -> the function has a registered hand port (class LANE); also the
     fe10 / fedraw group files game/frontend/fe10_*.c (entries of their fe10_<group>_entries[]);
     snapfree_/load10_adapters.c (race-load ports) are end-to-end checked only -> E2E.
     fe10 lists that no hand registry registers are drafts, not LANE.
  2. data/lane_tables.tsv: the per-function credits the lanes recorded (V1 / V2 / V3 levels from the
     race, physai, battle, crash, front end, boot, audio ... tables; LANE rows without a level for the
     boot lane and unlocks). Rows are applied in file order.
Each address keeps the strongest claim and the source that made it."""
import csv, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (tools/refactor/layout.py)
OVL_LO = 0x8038A400
RANK = {'V3': 9, 'V2': 8, 'V1': 7, 'LANE': 6, 'E2E': 5}
ADDR = re.compile(r'0x(8[0-9A-Fa-f]{7})')


def _rd(p):
    p = os.path.join(GCT, p[len('game/'):]) if p.startswith('game/') else os.path.join(ROOT, p)
    return open(p).read().splitlines() if os.path.exists(p) else []


class Lane:
    def __init__(self):
        self.ev = {}       # (imghint, addr) -> dict(level, source, name)
        self.names = {}    # (imghint, addr) -> lane name
        self.reg = {}      # (imghint, addr) -> registry file of a hand port installed at run time
        self.claims = {}   # (imghint, addr) -> every claim [dict(level, source, name)] (batch 12: per-implementation
                           # attribution in reachmap.py; ev/names keep the strongest claim / first name)
        self.hwonly = {}   # source key -> HWONLY outcomes the credit excludes (lane_tables.tsv)
        self.draft = {}    # (imghint, addr) -> (file, list, name) of a draft port in an fe10 list no registry
                           # registers not evidence, production runs a stub

    def put(self, img, a, level, source, name=None):
        k = (img, a)
        self.claims.setdefault(k, []).append({'level': level, 'source': source, 'name': name})
        cur = self.ev.get(k)
        if cur is None or RANK[level] > RANK[cur['level']]:
            self.ev[k] = {'level': level, 'source': source}
        if name and k not in self.names:
            self.names[k] = name

    def get(self, image, a):
        """image: static/game/ovl1/ovl2"""
        img = image if a >= OVL_LO and image in ('ovl1', 'ovl2') else '*'
        return self.ev.get((img, a)), self.names.get((img, a))

    def registered(self, image, a):
        """the hand-adapter registry file that installs a port of this address (pp_hand_install), or None"""
        img = image if a >= OVL_LO and image in ('ovl1', 'ovl2') else '*'
        return self.reg.get((img, a))

    def drafted(self, image, a):
        img = image if a >= OVL_LO and image in ('ovl1', 'ovl2') else '*'
        return self.draft.get((img, a))

    def all_claims(self, image, a):
        img = image if a >= OVL_LO and image in ('ovl1', 'ovl2') else '*'
        return self.claims.get((img, a), [])


def _img(a, hint):
    return hint if a >= OVL_LO else '*'


def load():
    L = Lane()
    # 1. adapter registries
    for p in sorted(layout.glob(GCT, 'ported/hand/*_adapters.c'), key=os.path.basename):
        rel = os.path.relpath(p, ROOT)
        base = os.path.basename(p)
        hint = 'ovl2' if base.startswith('battle') else 'ovl1'
        lvl = 'E2E' if base.startswith(('snapfree', 'load10')) else 'LANE'
        for m in re.finditer(r'"([A-Za-z_0-9]+)",\s*0x(8[0-9A-Fa-f]{7})u', open(p).read()):
            a = int(m.group(2), 16)
            L.put(_img(a, hint), a, lvl, rel, m.group(1))
            L.reg.setdefault((_img(a, hint), a), rel)
    # 1b. the fe10 / fedraw group files (game/frontend/fe10_<group>.c): their PPPortInfo entries are
    # registered through the fe10_<group>_entries[] lists that hand/fe10_adapters.c concatenates; entries
    # kept in a *_pending[] list are not registered and not counted (batch 11).
    # Batch 15: a list counts only when a production registry really registers it, i.e. it is named
    # in the `lists[]` initializer of a game/*/*_adapters.c registry (fe10_adapters.c,
    # playthru_adapters.c). The lane b13a draft lists fe10_ptrec / ptpg / ptcir / ptpak_entries compile but are
    # not registered: their functions are drafts (L.draft), production runs a stub there.
    registered_lists = set()
    for p in sorted(layout.glob(GCT, 'ported/hand/*_adapters.c'), key=os.path.basename):
        for m in re.finditer(r'\blists\[\]\s*=\s*\{([^}]*)\}', open(p).read()):
            registered_lists.update(re.findall(r'\b(fe10_\w+)\b', m.group(1)))
    for p in sorted(glob.glob(os.path.join(GCT, 'frontend/fe10_*.c'))):
        rel = os.path.relpath(p, ROOT)
        src = open(p).read()
        info = {m.group(1): (m.group(2), int(m.group(3), 16)) for m in re.finditer(
            r'PPPortInfo\s+(\w+)\s*=\s*\{\s*"([A-Za-z_0-9]+)",\s*0x(8[0-9A-Fa-f]{7})u', src)}
        for m in re.finditer(r'\b(fe10_\w+_(?:entries|validated))\[\]\s*=\s*\{([^}]*)\}', src):
            reg = m.group(1) in registered_lists
            for v in re.findall(r'&(\w+)', m.group(2)):
                if v in info:
                    nm, a = info[v]
                    k = (_img(a, 'ovl1'), a)
                    if reg:
                        L.put(k[0], a, 'LANE', rel, nm)
                        L.reg.setdefault(k, rel)
                    else:
                        L.draft.setdefault(k, (rel, m.group(1), nm))
    for k in list(L.draft):
        if k in L.reg:
            del L.draft[k]            # also in a registered list (fe10_ptpak_validated: 0x800D510C)
    # 2. the lanes' level tables (data/lane_tables.tsv)
    with open(os.path.join(HERE, 'data/lane_tables.tsv')) as f:
        for r in csv.DictReader((l for l in f if not l.startswith('#')), delimiter='\t'):
            a = int(r['addr'], 16)
            L.put(r['image'], a, r['level'], r['source'], r['name'] or None)
            if int(r['hwonly'] or 0):
                L.hwonly[r['source']] = int(r['hwonly'])
    return L


if __name__ == '__main__':
    L = load()
    out = os.path.join(HERE, 'data/lane_evidence.tsv')
    with open(out, 'w') as f:
        f.write('image\taddr\tlevel\tname\tsource\n')
        for (img, a), e in sorted(L.ev.items(), key=lambda kv: (kv[0][1], kv[0][0])):
            f.write('%s\t0x%08X\t%s\t%s\t%s\n' % (img, a, e['level'], L.names.get((img, a), ''), e['source']))
    print('%d lane entries -> %s' % (len(L.ev), out))
