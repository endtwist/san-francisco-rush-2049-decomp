"""Seeds for road_node_section_find (0x800B9A0C): road_graph_link_build calls it directly at the track load, (node i, position 0, &section, depth 0)
for each road node that is not type 2, so no session records a call. Per reference image of a race-type session with a loaded track (s2x2b_lib): the
road tables, checkpoints and walk record of that image, and the call of the link build for every node of the image's road graph
(road_graph.branch_count) that is not type 2, and for the main road (-1); the result word is a word of the caller's frame."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800B9A0C, 'sym': b'road_node_section_find', 'ret': 'i', 'sp': 0x8081A000}
ROAD_GRAPH = 0x801407F8          # road_graph: branch_count (u8), branches (pointer)
OUT = 0x8081A000 + 0x40          # the section word in the caller's frame


def _tracks():
    """one image per loaded road table (the images of one track give the same calls); an arena has no road graph (count 0) and no call"""
    seen, out = set(), []
    for f in L.images():
        w = L.words(f)
        key = (L.word(w, ROAD_GRAPH), L.word(w, ROAD_GRAPH + 4))
        if L.byte(w, ROAD_GRAPH) and key not in seen:
            seen.add(key)
            out.append(f)
    return out


IMAGES = _tracks()


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = dict(L.words(f))
        w.pop(OUT, None)
        count = L.byte(w, ROAD_GRAPH)
        base = L.word(w, ROAD_GRAPH + 4)       # the 16-byte branch records (type in the first byte)
        nodes = [k for k in range(count) if L.byte(w, base + 16 * k) != 2]
        for node in [-1] + nodes:
            out.append({'args': [node, 0, OUT, 0], 'words': w, 'kids': []})
    return out
