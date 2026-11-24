"""Seeds for options_menu_leave (0x800DA0BC), which no recorded session calls. The function (outside the attract states: gstate 0x801174B4 without a bit of the mask 0x7C03FFFE) releases
the UI boxes (ui_boxes_release_all(0)) and clears the title box (options_menu.title_box, 0x80116DA4); it removes the screen's blit (options_menu.blit, 0x80116D98, when set) with
RemoveBlit, runs view_frame_quads_free, and for each of the 32 rows of options_nodes (0x8011650C, 64 bytes each, the scene node handle at +4) whose handle is not -1 calls
scene_node_free(handle as s16, 0, 0) and sets the handle to -1; then list_mode (0x80116D0C) and the built flag (the top byte of the word at 0x80116D94) are 0.
The seeds state gstate with none, one, every bit of the mask and bits outside it; list_mode and built at 0, 1, other values; title box 0; blit 0 (a blit object would need the blit pool and its sprite
slot: RemoveBlit is not exercised); rows with no handle, one handle, several and all 32 (handles that name nodes of a small scene tree: 0 .. 5, in different rows, the first and the last included), the
scene (0x8012E700, 68-byte records: id, child and sibling halfwords; scene.root 0x8015B254; node count 0x80156990) as a chain, a tree with children, and a single node.
The callees ui_boxes_release_all (no box in use), view_frame_quads_free (no frame blit, no point list) and scene_node_free with scene_node_find_parent / scene_node_find_prev are `dc-direct`:
both sides run them. Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800DA0BC, 'sym': b'game/frontend/options_menu_leave.c', 'ret': 'v', 'sp': 0x8081A000}

GSTATE = 0x801174B4
NODES = 0x8011650C
TITLE, BLIT, LIST_MODE, BUILT = 0x80116DA4, 0x80116D98, 0x80116D0C, 0x80116D94
MODELS, ROOT, COUNT = 0x8012E700, 0x8015B254, 0x80156990

# scene trees: (root, count, [(id, child, sibling)])
BLIT_OBJ = 0x80301000           # a Blit: render_slot (halfword at +0x34), child pointer (+0x3C)
POOL, COUNT_B, UI_SPRITES = 0x80149450, 0x80149788, 0x80140BF0


def blit_words(slot_in_pool, count, render_slot, with_child=False):
    w = {BLIT: BLIT_OBJ, COUNT_B: count}
    for i in range(count):
        w[POOL + 4 * i] = BLIT_OBJ if i == slot_in_pool else 0x80302000 + 0x100 * i
    w[BLIT_OBJ + 0x34] = (render_slot & 0xFFFF) << 16 | 0x1234
    w[BLIT_OBJ + 0x3C] = 0
    w[UI_SPRITES + 32 * render_slot + 0x1C] = 0x01010101
    return w


TREES = [
    (0, 4, [(0x10, -1, 1), (0x11, -1, 2), (0x12, -1, 3), (0x13, -1, -1)]),
    (0, 6, [(0x10, 1, 3), (0x11, -1, 2), (0x12, -1, -1), (0x13, 4, 5), (0x14, -1, -1), (0x15, -1, -1)]),
    (0, 1, [(0x10, -1, -1)]),
    (2, 6, [(0x20, -1, -1), (0x21, -1, -1), (0x22, 3, 5), (0x23, -1, 4), (0x24, -1, -1), (0x25, -1, -1)]),
]


def scene_words(tree):
    root, count, nodes = tree
    w = {ROOT: (root & 0xFFFF) << 16 | 0x5A5A, COUNT: count}
    for i in range(8):
        ident, child, sib = nodes[i] if i < len(nodes) else (0xFFFF, -1, -1)
        w[MODELS + 68 * i + 0x14] = (ident & 0xFFFF) << 16 | (child & 0xFFFF)
        w[MODELS + 68 * i + 0x18] = (sib & 0xFFFF) << 16 | 0x7777
    return w


def seeds(D):
    out = []
    gstates = (0, 1, 2, 0x7C03FFFE, 0x80000000, 0x00000004, 0x04000000, 0x7C000000, 0xFFFFFFFF, 0x00040000, 0x7C03FFFF, 0x80040000)
    n = 0
    for g in gstates:
        for ti, tree in enumerate(TREES):
            cnt = tree[1]
            handle_sets = [{}, {0: 0}, {31: cnt - 1}, {5: cnt // 2, 6: 0}, {i: i % cnt for i in range(32)}, {3: cnt - 1, 4: 0, 20: 1 % cnt}]
            for hi, hs in enumerate(handle_sets):
                n += 1
                if (g not in (0, 0x7C03FFFE)) and (n % 3):
                    continue
                words = {GSTATE: g, TITLE: 0, BLIT: 0, LIST_MODE: (0, 1, 5, 0x80000000)[n % 4], BUILT: (0, 0x01000000, 0xFF000000, 0x00FFFFFF)[(n // 2) % 4]}
                words.update(scene_words(tree))
                for i in range(32):
                    words[NODES + 64 * i + 4] = hs.get(i, 0xFFFFFFFF) & 0xFFFFFFFF
                    words[NODES + 64 * i] = (i * 0x01010101) & 0xFFFFFFFF
                out.append({'args': [], 'words': words})
    # the screen's blit is set: RemoveBlit (a `dc-direct` callee) takes it out of the blit pool; objects for the pointers (`dc-objects`)
    for g in (0, 0x7C03FFFE, 1):
        for slot_in_pool, count in ((0, 1), (1, 2), (2, 3), (0, 3)):
            for render_slot in (3, 199):
                n += 1
                words = {GSTATE: g, TITLE: 0, LIST_MODE: 5, BUILT: 0x01000000}
                words.update(blit_words(slot_in_pool, count, render_slot))
                words.update(scene_words(TREES[n % len(TREES)]))
                for i in range(32):
                    words[NODES + 64 * i + 4] = 0xFFFFFFFF
                out.append({'args': [], 'words': words})
    return out
