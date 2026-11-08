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
| `start/snap_*.gz` | start-state RDRAM images captured from the ROM in the emulator (`scripts/make_snapshots.sh`; provenance docs/061 sec. 3) | GameCore.load; car names (ROM table 0x80110D70 in snap_t1_car00, docs/061 P3.5) | STAND-IN for the boot / race-init path (not ported) |
| `frontend/` | `fe_globals.bin`, `fe_module_state.bin` (front-end RAM slices), `rom_strings.json` | Frontend (RushFrontend) | |
| `ui/` | ROM font sheets + metrics, `menu_bg.png` | ROMFont, MenuOverlay | |
| `dev/decomp_trajectory.json` | the old RushPhysics trajectory (self-test comparison column) | SelfTest | dev only |
| `data/<id>.bin` | game data resources served behind the resource loader 0x80097164 (data lane) | — | empty |

Moved here from `Sources/Resources` by `scripts/migrate_resources.py`
(`.rgba` + manifest -> keyed PNG). Files only the removed legacy renderer
used are in `../Legacy/` (not read by the app).
