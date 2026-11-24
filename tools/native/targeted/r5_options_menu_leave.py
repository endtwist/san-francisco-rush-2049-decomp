"""Seeds for options_menu_leave (0x800DA0BC), which no recorded session calls. The function (outside the attract states: gstate 0x801174B4 without a bit of the mask 0x7C03FFFE) releases
the UI boxes (ui_boxes_release_all(0)) and clears the title box (options_menu.title_box, 0x80116DA4); it removes the screen's blit (options_menu.blit, 0x80116D98, when set) with
RemoveBlit, runs view_frame_quads_free, and for each of the 32 rows of options_nodes (0x8011650C, 64 bytes each, the scene node handle at +4) whose handle is not -1 calls
scene_node_free(handle as s16, 0, 0) and sets the handle to -1; then list_mode (0x80116D0C) and the built flag (the top byte of the word at 0x80116D94) are 0.
The seeds state gstate with none, one, every bit of the mask and bits outside it; the blit pointer 0 and a heap address; title box 0 and an address; rows with no handle, every handle,
a few handles (0, 1, 5, 60, 0x7FFF, 0x8000, 0xFFFF, 0x12345, -2) in different rows (the last row and the first); list_mode and built at 0, 1, other values.
The callees are `dc-inline` with link stubs (r5_u11_stubs_options_menu_leave.c): the reference runs the real ports and records what they did. Entry only (seed_cases.py)."""
TEMPLATE = {'addr': 0x800DA0BC, 'sym': b'game/frontend/options_menu_leave.c', 'ret': 'v', 'sp': 0x8081A000}

GSTATE = 0x801174B4
NODES = 0x8011650C
TITLE, BLIT, LIST_MODE, BUILT = 0x80116DA4, 0x80116D98, 0x80116D0C, 0x80116D94
BLIT_OBJ = 0x80301000


def seeds(D):
    out = []
    gstates = (0, 1, 2, 0x7C03FFFE, 0x80000000, 0x00000004, 0x04000000, 0x7C000000, 0xFFFFFFFF, 0x00040000, 0x7C03FFFF, 0x80040000)
    handle_sets = [
        {},
        {i: i * 3 + 1 for i in range(32)},
        {0: 0}, {31: 1}, {5: 0x7FFF}, {6: 0x8000}, {7: 0xFFFF}, {8: 0x12345}, {9: 0xFFFFFFFE}, {0: 5, 31: 60}, {3: 2, 4: 3, 5: 4},
        {i: 0xFFFFFFFF for i in range(32)},
        {i: (0xFFFFFFFF if i % 2 else 7) for i in range(32)},
    ]
    n = 0
    for g in gstates:
        for hs in handle_sets:
            for blit in (0, BLIT_OBJ):
                n += 1
                if (n % 3) and blit and g not in (0, 0x7C03FFFE):
                    continue
                words = {GSTATE: g, TITLE: (0, 0)[n % 2], BLIT: blit, LIST_MODE: (0, 1, 5, 0x80000000)[n % 4], BUILT: (0, 0x01000000, 0xFF000000, 0x00FFFFFF)[(n // 2) % 4]}
                for i in range(32):
                    words[NODES + 64 * i + 4] = hs.get(i, 0xFFFFFFFF)
                    words[NODES + 64 * i] = (i * 0x01010101) & 0xFFFFFFFF
                if blit:
                    words[blit] = 0
                out.append({'args': [], 'words': words})
    return out
