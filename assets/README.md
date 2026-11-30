# assets/

Exported game content for study and modding. The repository ships none of it: every file here is made
from game data you supply. Neither app reads this folder.

| folder | made by | input |
|---|---|---|
| `audio/` | `./extract.sh` (`tools/audio/extract_audio.py`): MusyX banks, songs, the 195 samples as WAV | your N64 ROM |
| `cut/` | `./extract.sh` (`tools/census/extract_cut.py`): cartridge content no load path reaches | your N64 ROM |
| `tracks/`, `cars/` | `tools/content/export_all.py`: venue and car meshes (GLB) and textures | emulator RDRAM captures of each venue and car, plus Rice texture dumps (`tools/content/extract_all.sh capture`, `tools/content/paths.py`) |
| `dc_cut/raw/` | `tools/dc/extract_dm.py`: the arena files of four Dreamcast builds (`hashes.json` lists them) | your Dreamcast GD-ROM images in `dc-versions/` |
| `dc_cut/<arena>/` | `tools/dc/export_arena.py` | `dc_cut/raw/` |
| `arcade_cut/` | `tools/arcade/rip_track8.py`: the two unreleased arcade courses (see the READMEs there) | your arcade hard-disk image `sf2049-chd/sf2049se.chd` (Special Edition; `--te sf2049te.chd` cross-checks), and `chdman` |

`references/hidden-and-cut-content.md` and `references/arcade-and-dreamcast-editions.md` describe the
content.
