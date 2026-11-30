# Rush2049-Mac/Resources — the single resources folder

Both apps and the test tools read the game data from one folder. The repository ships none of it:
`./extract.sh` at the repository root writes it from your own San Francisco Rush 2049 (USA) ROM
(`tools/extract/extract_rom.py`). These paths are in `.gitignore`.

Location at run time (first that holds `data/MANIFEST.txt`): `$RUSH_RESOURCES`,
`<executable dir>/Resources`, `<app bundle>/Contents/Resources/Resources`, this folder in the dev tree,
`~/Library/Application Support/Rush2049/Resources` (`Sources/Core/ResourceFolder.swift`). When none has
the data, the Mac app asks for the ROM and extracts it into the Application Support folder.

| path | what | read by | written by |
|---|---|---|---|
| `data/` | every cartridge read the game makes: `res/NNN_<label>.bin` (resource NNN as the loader leaves it, all 183), `code/<image>/<name>_<vram>.bin` (the data sections of the code images; no code is extracted), `MANIFEST.txt` (format: references/rom-and-resources.md) | gcb_resources_init, gcb_boot_start, the test runners | `./extract.sh` (tools/standalone/extract.py) |
| `ui/` | the two menu fonts as sheets (`font_big0/1.png`, `font_small0/1.png`) and their glyph boxes (`font_metrics.json`), from font resources 35 / 32 and metrics 51 / 48 | ROMFont (the debug overlay), Rush2049-Win overlay.c | `./extract.sh` |
| `textures/<KEY>.png`, `textures/aliases.json` | optional replacement textures, keyed by the references/display-lists-and-textures.md texture key, any resolution (UVs stay in the original texel space). Without them the renderer draws the texels the game loads. | RenderHLE | you (a texture pack) |
| `models/<OBJ>[_LOD<n>].glb` | optional per-object meshes keyed by OBJS name + LOD | RenderHLE model library | you |
| `dev/decomp_trajectory.json` | the old RushPhysics trajectory (self-test comparison column) | SelfTest | committed |
