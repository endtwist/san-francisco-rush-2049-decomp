# Rush2049-Mac/Resources — the single resources folder

docs/056 sec. 9 ("one resources folder, no ROM step, no override layer"),
docs/061 sec. 1. The app reads every asset from this folder and nothing else:
no first-launch ROM unpacking, no SwiftPM resource bundle for game data, no
separate override folder. To swap an asset, replace its file here.

Location at run time (first that exists): `$RUSH_RESOURCES`,
`<executable dir>/Resources`, `<app bundle>/Contents/Resources/Resources`,
this folder in the dev tree (`Sources/Core/ResourceFolder.swift`).

| path | what | read by | status |
|---|---|---|---|
| `textures/<KEY>.png` | every extracted venue/car texture, named by its docs/062 key (16 hex digits); any resolution (UVs stay in the original texel space) | SceneAssets (stand-in scene), RenderHLE (`resources/textures/<KEY>.png` replaces the decoded texture with that key) | 1,323 files |
| `models/<OBJ>[_LOD<n>].glb` | per-object meshes keyed by OBJS name + LOD (docs/065 sec. 6) | RenderHLE model library | empty |
| `meshes/<name>_mesh.json`, `meshes/<name>_textures.json` | stand-in scene meshes (whole venue / whole car, from the content extractors, docs/050/053) and their texture tables (key -> w, h, cms, cmt, provenance) | SceneAssets | STAND-IN: replaced by the HLE renderer once the game's DL builders run |
| *(no `start/`, no `frontend/`)* | removed (docs/075): no RAM snapshot is read at run time. Every venue / car starts from the game's own code (power-on boot from this folder, the game's menus, the game's race load: `gcb_standalone_start`); the menus' music state is the game's own main menu; the front-end RAM slices come from the game's own SELECT MODE state (`gcb_standalone_read`); car names from the game's data section (`gcb_resource_ram_read`). The old images are development test fixtures under `dumps/standalone/fixtures/` | | |
| `ui/` | ROM font sheets + metrics, `menu_bg.png` | ROMFont, MenuOverlay | |
| `dev/decomp_trajectory.json` | the old RushPhysics trajectory (self-test comparison column) | SelfTest | dev only |
| `data/` | cartridge-derived game data written once by `tools/playable/make_resources.py Rush2049-Mac/Resources` (docs/072 sec. 1): `boot.bin` (IPL3 copy), `code_XXXXXX.bin` (code images), `NNN.bin` (resource id NNN as the loader leaves it), `MANIFEST.txt`. **Never committed** (`../.gitignore`). | gcb_resources_init (PI reads: boot.bin + raw resources, e.g. the MusyX sample bank 009.bin), gcb_boot_start (RUSH_BOOT=1: everything) | 187 files |

Moved here from `Sources/Resources` by `scripts/migrate_resources.py`
(`.rgba` + manifest -> keyed PNG). Files only the removed legacy renderer
used are in `../Legacy/` (not read by the app).
