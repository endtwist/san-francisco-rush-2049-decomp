#!/usr/bin/env python3
"""lane_evidence.py — evidence of the hand-port lanes that tools/port/report.py does not count
(docs/079 sec. 3.3). Used by reachmap.py; run alone to rewrite data/lane_evidence.tsv.

Sources, machine-readable first:
  1. production adapter registries game/*/*_adapters.c (every `"name", 0xADDRu`
     PPPortInfo / HI() entry) -> the function has a registered hand port (class LANE); also the
     fe10 / fedraw group files game/frontend/fe10_*.c (entries of their fe10_<group>_entries[]);
     snapfree_/load10_adapters.c (race-load ports) are end-to-end checked only -> E2E.
  2. per-function level tables (markdown rows holding an address and a V1/V2/V3 token; the
     last token of the row wins): game/race/STATUS.md, docs/066 (race), docs/067 (physai),
     docs/077 sec. 10 (0x800C5644 face contact), docs/078 sec. 4 (crash10 V3 table: crash_detect,
     crash_wreck_timer, crash_effect_spawn; batch 12 core lane, docs/088), docs/082 item 1 (raceframe: sec. 1.2 table and the
     shipped fe10_attract.c per-function table sec. 1.3.1; rows of sec. 1.4 on are not read) and
     docs/076 sec. 11.1 (fedraw port table, `level` column), docs/096 secs. 2-3 (batch 13 lane B: boot /
     front-end boot ports, osAiSetNextBuffer, the renderer lane's hand ports; per-function V3 tables), docs/105 sec. 2
     (batch 14 post-race ports, per-function table),
     docs/104 sec. 2 (batch 15 drafts: the lane b13a RECORDS / TOTALS / circuit / pak drafts registered at V3),
     docs/119 sec. 2 (final pass lane A: the ported DEFLATE decoder game/boot/boot_inflate.c, per-function table),
     docs/106 secs. 2-4 (batch 15 lane L: the race-load ports re-measured on oracle_load, the playthrough
     ports of fe10_ptres / ptpak_validated, the boot thread bodies; per-function tables), docs/114 sec. 5, docs/117 sec. 2
     (batch 15 lane G4: MaxPathZeroControls / mines_object_hit added to fe10_ptpak_validated), docs/116 sec. 2
     (lane F final: the fe10 / boot front-end overlay ports re-measured or newly ported and registered).
     fe10 lists that no hand registry registers (lane b13a drafts) are drafts, not LANE (docs/106 sec. 1).
  3. battle (docs/068 sec. 8 rule): every `validated` row of game/battle/STATUS.md is V2
     ("V2 until mutation is run"), the docs/068 mutation table rows with kill >= 80 % are V3,
     the docs/068 "still below 80 %" table rows are V1. ovl2 addresses.
  4. boot lane docs/072 (`boot_*.c` file table: boot spine, scheduler, VI, gfx, libultra,
     front-end overlay rows) and unlocks docs/054 (function table) -> LANE, no level stated.
Each address keeps the strongest claim and the source that made it."""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133)
OVL_LO = 0x8038A400
RANK = {'V3': 9, 'V2': 8, 'V1': 7, 'LANE': 6, 'E2E': 5}
ADDR = re.compile(r'0x(8[0-9A-Fa-f]{7})')


def _rd(p):
    p = os.path.join(GCT, p[len('game/'):]) if p.startswith('game/') else os.path.join(ROOT, p)
    return open(p).read().splitlines() if os.path.exists(p) else []


_REN = None


def _newname(img, a, name):
    """The lane tables (docs/066, 067, 096 ... and game/*/STATUS.md) are history and keep the names of their day: the
    name of an address is its new name from tools/refactor/function_names.tsv (docs/132, applied: docs/140), decided by
    the address, so a chained rename (osSendMesg / osJamMesg) cannot pick the wrong function."""
    global _REN
    if _REN is None:
        import csv
        _REN = {}
        for fn in ('function_names.tsv', 'function_names_extra.tsv'):
            p = os.path.join(ROOT, 'tools/refactor', fn)
            if os.path.exists(p):
                for r in csv.DictReader([l for l in open(p) if not l.startswith('#')], delimiter='\t'):
                    if r['proposed']:
                        _REN[(r['image'] if r['image'] in ('ovl1', 'ovl2') else '*', int(r['addr'], 16))] = r['proposed']
    return _REN.get((img, a), name) if name else name


class Lane:
    def __init__(self):
        self.ev = {}       # (imghint, addr) -> dict(level, source, name)
        self.names = {}    # (imghint, addr) -> lane name
        self.reg = {}      # (imghint, addr) -> registry file of a hand port installed at run time
        self.claims = {}   # (imghint, addr) -> every claim [dict(level, source, name)] (batch 12: per-implementation
                           # attribution in reachmap.py; ev/names keep the strongest claim / first name)
        self.draft = {}    # (imghint, addr) -> (file, list, name) of a draft port in an fe10 list no registry
                           # registers (batch 15, docs/106): not evidence, production runs a stub

    def put(self, img, a, level, source, name=None):
        name = _newname(img, a, name)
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
    # Batch 15 (docs/106): a list counts only when a production registry really registers it, i.e. it is named
    # in the `lists[]` initializer of a game/*/*_adapters.c registry (fe10_adapters.c,
    # playthru_adapters.c). The lane b13a draft lists fe10_ptrec / ptpg / ptcir / ptpak_entries compile but are
    # not registered (docs/095 sec. 2.2): their functions are drafts (L.draft), production runs a stub there.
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
    # 2. level tables
    # (source, overlay hint, first line of the read section, first line after it); None = whole file
    for src, hint, beg, end in (('game/race/STATUS.md', 'ovl1', None, None),
                                ('docs/066-race-completion.md', 'ovl1', None, None),
                                ('docs/067-physai-physics-ai-v3.md', 'ovl1', None, None),
                                ('docs/077-race-load-v3.md', 'ovl1', None, None),
                                ('docs/078-crash-wreck-respawn.md', 'ovl1', '## 4.', '## 5.'),
                                ('docs/082-raceframe.md', 'ovl1', '## Item 1', '### 1.4'),
                                ('docs/076-select-track-car-select.md', 'ovl1', '### 11.1', '### 11.2'),
                                ('docs/096-lane-b-evidence.md', 'ovl1', '## 2.', '## 4.'),
                                ('docs/105-post-race-ports.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/106-lane-L.md', 'ovl1', '## 2.', '## 5.'),
                                ('docs/110-lane-unattributed.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/114-lane-objects-ai-track-camera.md', 'ovl1', '## 5.', '## 6.'),
                                ('docs/104-draft-ports-validated.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/117-final-hud-modes.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/116-final-frontend.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/119-final-audio-deflate.md', 'ovl1', '## 2.', '## 3.'),
                                ('docs/125-cleanup-ports-modes-hud.md', 'ovl1', '## 2.', '## 3.')):
        inside = beg is None
        for i, l in enumerate(_rd(src), 1):
            if beg is not None:
                if l.startswith(beg):
                    inside = True
                elif end is not None and l.startswith(end):
                    inside = False
            if not inside or not l.startswith('|'):
                continue
            lv = re.findall(r'\bV([123])\b', l)
            cells = [c.strip() for c in l.strip('|').split('|')]
            ads = next((ADDR.findall(c) for c in cells if ADDR.search(c)), [])   # first cell with an address
            if not lv or not ads:
                continue
            if src.startswith('docs/077') and '0x800C5644' not in l:
                continue                     # docs/077: only the sec. 10 face-contact row (race-load ports are E2E)
            nm = cells[0].strip('`* ') if cells and not ADDR.match(cells[0]) else None
            for a_ in ads:
                a = int(a_, 16)
                L.put(_img(a, hint), a, 'V' + lv[-1], '%s:%d' % (src, i), nm)
    # 3. battle
    for i, l in enumerate(_rd('game/battle/STATUS.md'), 1):
        if l.startswith('|') and 'validated' in l:
            cells = [c.strip() for c in l.strip('|').split('|')]
            for a_ in ADDR.findall(cells[1] if len(cells) > 1 else ''):
                a = int(a_, 16)
                L.put(_img(a, 'ovl2'), a, 'V2', 'game/battle/STATUS.md:%d (V2 per docs/068 sec. 8)' % i,
                      cells[0].replace('**main**', '').strip())
    d68 = _rd('docs/068-battle-completion.md')
    sect = None
    for i, l in enumerate(d68, 1):
        if l.startswith('**Mutation (V3)**'):
            sect = 'mut'
        elif l.startswith('**Still below 80 %'):
            sect = 'v1'
        elif l.startswith('## '):
            sect = None
        if sect and l.startswith('| 0x8'):
            cells = [c.strip() for c in l.strip('|').split('|')]
            ads = [int(x, 16) for x in ADDR.findall(cells[0])]
            if sect == 'mut':
                m = re.search(r'(\d+)/(\d+)', cells[1])
                if m and int(m.group(1)) >= 0.8 * int(m.group(2)):
                    for a in ads:
                        L.put(_img(a, 'ovl2'), a, 'V3', 'docs/068-battle-completion.md:%d' % i)
            else:
                for a in ads:              # V1 overrides the blanket V2 of the STATUS rows
                    k = (_img(a, 'ovl2'), a)
                    if k in L.ev and L.ev[k]['level'] == 'V2':
                        L.ev[k] = {'level': 'V1', 'source': 'docs/068-battle-completion.md:%d' % i}
                        for c in L.claims.get(k, []):
                            if c['level'] == 'V2' and 'battle/STATUS.md' in c['source']:
                                c['level'] = 'V1'
                                c['source'] += ' -> V1 docs/068-battle-completion.md:%d' % i
    # 4. boot lane + unlocks (LANE, no level stated)
    for i, l in enumerate(_rd('docs/072-boot-main-loop.md'), 1):
        if re.match(r'\| `boot_\w+\.c`', l):
            for a_ in ADDR.findall(l):
                a = int(a_, 16)
                L.put(_img(a, 'ovl1'), a, 'LANE', 'docs/072-boot-main-loop.md:%d' % i)
    for i, l in enumerate(_rd('docs/054-unlocks-cheats.md'), 1):
        if l.startswith('| 0x8') and '`' in l:
            nm = re.search(r'`(\w+)`', l)
            for a_ in ADDR.findall(l.split('|')[1]):
                a = int(a_, 16)
                L.put(_img(a, 'ovl1'), a, 'LANE', 'docs/054-unlocks-cheats.md:%d' % i, nm.group(1) if nm else None)
    return L


if __name__ == '__main__':
    L = load()
    out = os.path.join(HERE, 'data/lane_evidence.tsv')
    with open(out, 'w') as f:
        f.write('image\taddr\tlevel\tname\tsource\n')
        for (img, a), e in sorted(L.ev.items(), key=lambda kv: (kv[0][1], kv[0][0])):
            f.write('%s\t0x%08X\t%s\t%s\t%s\n' % (img, a, e['level'], L.names.get((img, a), ''), e['source']))
    print('%d lane entries -> %s' % (len(L.ev), out))
