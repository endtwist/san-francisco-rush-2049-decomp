#!/usr/bin/env python3
"""seed specs that name an entry per function (r2u6_*): a wrapper module sets TEMPLATE and the entry."""
import concurrent.futures as cf, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
CASES = '/tmp/native-r4-int/w/cases'
REF = '/tmp/native-r4-int/w/ref/game'
W = '/tmp/native-r4-int/w/wrap'
os.makedirs(W, exist_ok=True)
fn = {}
for l in open('/tmp/native-r4-int/w/fnlist.tsv'):
    p = l.rstrip('\n').split('\t')
    fn[p[0]] = (int(p[1], 16), p[2])
INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?,\s*"[^"]*",\s*\'(\w)\'')
jobs = []
T = ROOT + '/tools/native/targeted/'
ENT = [
    ('r2u6_track_cases', 'walk_next', 'path_walk_next'), ('r2u6_track_cases', 'walk_prev', 'path_walk_prev'),
    ('r2u6_track_cases', 'retreat', 'path_pos_retreat'), ('r2u6_track_cases', 'box_find', 'road_box_scene_find'),
    ('r2u6_misc_cases', 'blit_callbacks', 'callback_init'), ('r2u6_misc_cases', 'blit_callbacks', 'struct_callback_init'),
    ('r2u6_sound_cases', 'speed_wrapper', 'speed_mode0_wrapper'), ('r2u6_sound_cases', 'sfx_flag', 'sfx_flag_set_effects_volume'),
    ('r2u6_sound_cases', 'music_selected', 'music_start_selected'),
    ('r2u6_target_cases', 'stationary', 'target_hit_stationary_start'), ('r2u6_target_cases', 'turn', 'target_hit_turn_start'),
    ('r2u6_target_cases', 'knockdown', 'target_knockdown_start'), ('r2u6_target_cases', 'visual', 'target_visual_start'),
    ('r2u6_target_cases', 'pickup', 'target_pickup_collect'),
    ('r2u6_gate_cases', 'seeds', 'gate_cross_indices_update'),
    ('r2u6_cases', 'volume_queue', 'snd_master_volume_queue'), ('r2u6_cases', 'sync_register', 'sync_entry_register'),
]
for mod, entry, name in ENT:
    if name not in fn:
        print('no function', name)
        continue
    addr, src = fn[name]
    s = open(ROOT + '/' + src, errors='replace').read()
    m = [x for x in INFO.finditer(s) if x.group(2) == name]
    ret = m[0].group(4) if m else 'v'
    hd = s[:6000] + ''.join(l for l in open(ROOT + '/tools/native/dc_headers.tsv') if l.startswith(src + '\t'))     # the directives live in the sidecar
    dctree = 'dc-inline' in hd or 'dc-direct' in hd
    w = '%s/%s_%s.py' % (W, mod, name)
    open(w, 'w').write(
        "import importlib.util\n_s = importlib.util.spec_from_file_location('m', %r)\n_m = importlib.util.module_from_spec(_s)\n_s.loader.exec_module(_m)\n"
        "TEMPLATE = {'addr': 0x%08X, 'sym': b'', 'ret': %r}\n\n\ndef seeds(D):\n    return _m.%s(D)\n" % (T + mod + '.py', addr, ret if ret in 'vif' else 'i', entry))
    jobs.append((w, addr, dctree, name))


def run(j):
    w, addr, dctree, name = j
    r = subprocess.run([sys.executable, T + 'seed_cases.py', '--cases', CASES, '--ref-tree', REF, '--fn', '0x%08X' % addr, '--spec', w] +
                       (['--dc-tree', 'game'] if dctree else []), capture_output=True, text=True, cwd=ROOT)
    return name, addr, r.returncode, (r.stdout + r.stderr).strip().splitlines()[-1:] or ['']


with cf.ThreadPoolExecutor(2) as ex:
    for name, addr, rc, t in ex.map(run, jobs):
        print('%-34s 0x%08X rc=%d %s' % (name, addr, rc, t[0][:200]), flush=True)
