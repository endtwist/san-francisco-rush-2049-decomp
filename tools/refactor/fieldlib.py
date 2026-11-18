"""tools/refactor/fieldlib.py -- shared helpers of the phase-2 field naming tools (not run on its own).

  load_sites(scan)         static ld/st sites of a scan.py table, parameters resolved as statemap.py does
  SiteResolver             static site -> state_map key (scalar addr, or base+offset of an array field)
  lane_of(name, file)      the naming lane (1..4) of a function by its real role
  is_bulk(name)            memcpy/heap/DMA-style function (blob rule, see field_coverage.py)
  load_array_counts()      data/array_real_counts.tsv written by field_groupings.py
"""
import collections, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import statemap as sm

DATA = os.path.join(HERE, 'data')
COUNTS = os.path.join(DATA, 'array_real_counts.tsv')


def load_sites(scan):
    """-> [Acc] of kind ld/st; a site resolved through a parameter with several callers counts once"""
    accs, _, _ = sm.resolve_params(sm.load_scan(scan))
    return [a for a in accs if a.kind in ('ld', 'st') and not a.via.startswith('param-extra')]


def load_array_counts(path=COUNTS):
    """{(base, stride): real element count}"""
    out = {}
    if os.path.exists(path):
        for l in open(path):
            if l.startswith('#') or l.startswith('base\t') or not l.strip():
                continue
            t = l.rstrip('\n').split('\t')
            out[(int(t[0], 16), int(t[1], 16))] = int(t[2])
    return out


class SiteResolver:
    def __init__(self, counts=None):
        """counts None = the real counts and split rows of field_groupings.py; a dict = exactly those, no split rows"""
        _, irows = sm.tsv(os.path.join(DATA, 'address_inventory.tsv'))
        self.counts = counts if counts is not None else load_array_counts()
        self.scalar = set()
        sp = os.path.join(DATA, 'field_splits.tsv')
        if counts is None and os.path.exists(sp):
            for l in open(sp):
                t = l.split('\t')
                if t[0] == 'split':
                    self.scalar.add(int(t[1], 16))
        self.arrays = collections.defaultdict(set)      # stride -> bases
        self.kmap = {}                                  # (base, stride, off) -> key
        for r in irows:
            if r[1] == 'scalar':
                self.scalar.add(int(r[0], 16))
            else:
                b, S, off = int(r[2], 16), int(r[3], 16), int(r[4], 16)
                self.arrays[S].add(b)
                self.kmap[(b, S, off)] = r[0]

    def key(self, a):
        """state_map key of a site, or None (unresolved class, or an address no row covers)"""
        if a.cls == 'abs':
            ad = int(a.addr, 16)
            if ad in self.scalar:
                return '0x%08X' % ad
            for S, bs in self.arrays.items():
                for b in bs:
                    if b <= ad < b + S * 8:
                        n = self.counts.get((b, S))
                        if n is not None and (ad - b) // S >= n:
                            continue
                        k = self.kmap.get((b, S, (ad - b) % S))
                        if k:
                            return k
            return None
        if a.cls == 'indexed':
            S = int(a.stride.split(',')[0])
            ad = int(a.addr, 16)
            best = None
            for b in self.arrays.get(S, ()):
                if b - S < ad < b + S * 64 and (best is None or abs(ad - b) < abs(ad - best)):
                    best = b
            if best is None:
                return None
            return self.kmap.get((best, S, (ad - best) % S))
        return None


# ---- roles ---------------------------------------------------------------------------------------------------
DIR_LANE = {}
for _d in 'ai cars physics crash'.split():
    DIR_LANE[_d] = 1
for _d in 'race track camera objects'.split():
    DIR_LANE[_d] = 2
for _d in 'frontend hud input save unlocks modes battle debugmenu'.split():
    DIR_LANE[_d] = 3
# everything else (audio render memory boot runtime math libc libultra inflate core ...) is lane 4

# name-prefix overrides of the directory (a function misfiled in game/<dir> goes by what it does); first match wins
NAME_LANE = [
    (3, r'^(audio_options|video_options|mainui|fe_|hud_|race_hud|rdl_hud|call_hud|fwd_hud|text_|pak_note|pak_block|'
        r'controller_and_player_input|input_and_ctrl|race_stats_commit|menu_)'),
    (2, r'^(split_views|venue_|view_|viewed_|camera|trk_|track_)'),
    (1, r'^(set_catchup|skid_|car_spark|ai_|phys_|hp_)'),
    (4, r'^(snd_|dl_|res_|tex_|profile_|rand|Random|et_rand|sinf|cosf|rom_(sin|cos|asin|quat|mat3)|trig_|vec3_|mat3_|rot_[xyz]|'
        r'heap_|dma_|memcpy|memmove|memset|bcopy|bzero|str(n?cmp|n?cpy|len))'),
]
NAME_LANE = [(l, re.compile(p)) for l, p in NAME_LANE]
PREFIX = re.compile(r'^(?:pp_)?(?:thunk_)?(?:ext_[0-9A-Fa-f]{8}_)?(?:hb_b_[0-9A-Fa-f]{8}_|hb_[0-9A-Fa-f]{8}_?|b_[0-9A-Fa-f]{8}_)?')


def stripped(name):
    n = name
    for _ in range(3):
        m = PREFIX.match(n)
        if not m or not m.group(0):
            break
        n = n[m.end():]
    return n


def lane_of(name, file):
    """1..4, or 0 when nothing is known (a trace-only port with no function in the tree)"""
    if name == '?' and not file:
        return 0
    n = stripped(name)
    for lane, rx in NAME_LANE:
        if rx.search(n):
            return lane
    if file:
        top = file.split('/')[0]
        return DIR_LANE.get(top, 4)
    return 4


BULK = re.compile(r'(heap_|memcpy|memmove|memset|bcopy|bzero|^str(n?cmp|n?cpy|len)|dma|relocate|rebase|poison|checksum|'
                  r'fixup|records_mark|_copy($|_)|zero|inflate|decomp|unpack|sample_cache|codebook_cache|_alloc$|_free$|pool_)')


def is_bulk(name):
    return bool(BULK.search(stripped(name)))
