# Resource loaders

The native loaders (`game/native/loaders/`) turn a decoded resource file into ordinary C structs with real
pointers. They cover every resource format of the cartridge. This file describes what a loader builds, the
native structs of each format, the formats that the game parses a second time after loading, and how the
game uses the loaders.

The resource table, the resource ids and the compression formats are in rom-and-resources.md. The byte
layouts of the formats are in tracks-and-roads.md, cars-and-models.md, display-lists-and-textures.md and
audio-musyx.md. How the loaded objects fit into the rest of the native state is in native-design.md.

## What a loader builds

A loader reads the decoded resource file (`res/NNN_*.bin` of the resources folder; nothing reads the ROM)
and builds native structs from it:

- Fields are converted from big-endian when they are read (`nl_be16`, `nl_be32`, `nl_bef32` in
  `nl_core.h`), never by reinterpreting bytes.
- Offsets and addresses inside the file become host pointers into other native arrays or byte runs of the
  same resource. The structs store no N64 address.
- Every native array and byte run is registered in an address map (`NlAddrMap`) with the N64 address it had
  in the original game. `nl_res_n64` gives the address of a pointer and `nl_map_host` the pointer of an
  address, for the renderer's display-list words and for serializers.
- Display lists stay byte command buffers (output for the graphics chip, not game state), in the relocated
  form the original loader leaves. The renderer resolves their address words through the map.
- Pointer-free records are described once in `tools/loaders/layouts.spec`; `tools/loaders/gen_layouts.py`
  generates their structs with big-endian readers and writers (`nl_gen.h`, 35 record types). Bytes no field
  covers are kept as `pad_XX` runs, so writing a record back gives the file's bytes. Records with pointers
  and the loader logic are written by hand next to their format.

The entry point is `nl_res_load(id, file, size, params, &err)`, which returns an `NlRes`. `NlLoadParams`
carries what the original relocation reads from the game's state: the block's base address, the relocation
mask (`flags`: 2 or 4 for one or two human players, 16 or 8 for the high or low detail option), the mirror
flag and whether this is the first load or a relocation after a heap move. Typed access is
`nl_res_objs`, `nl_res_strings`, `nl_res_fontmetrics`, `nl_res_placement`, `nl_res_road`, `nl_res_route`,
`nl_res_sdir`, `nl_res_proj`, `nl_res_pool`, `nl_res_song` and `nl_res_samples`. `nl_res_serialize_loaded`
writes the bytes the game's `res_load` leaves in memory, and `nl_res_serialize` the bytes after the format's
second stage (below).

```c
NlLoadParams p = { .base = 0x80500000u, .flags = 10 /* 1 player, low detail */, .mirror = 0, .first = 1 };
const char *err;
NlRes *r = nl_res_load(90, file_bytes, file_size, &p, &err);   /* res/090_car02_ROCKET_ZX.bin */
const NlModel *m = nl_objs_find_model(nl_res_objs(r), "CAR3FRAME1");
u32 addr = nl_res_n64(r, m->level[0].dl);                      /* where the original had that display list */
nl_res_free(r);
```

The library is plain C11 and depends only on zlib (for ghost frames). It includes nothing of the game
runtime.

## Formats

| format | resource ids | native structs |
|---|---|---|
| OBJS container | 22-37 fonts, 54-87 front end, HUD, effects and props, 88-100 cars, 101-119 levels | `NlObjs`: the chunk table; `NlModel` (OBHD: four detail levels, each with a display list and a vertex pool); `NlTexture` (TXHD); `NlPalette` (PLHD); `NlPathHead` and `NlPathKey` (PTHD, PATH); the IMAG, TXLD and OBJS chunks as byte runs |
| strings | 0-5 | `NlStrings`: six tables (three string pointer tables, three u16 tables) and the text |
| font metrics | 38-53 | `NlFontMetrics`: header, glyph records, kerning matrix |
| placement | 120-138 | `NlPlacement`: chunk table, WHDR (`NlWorldHead`), `NlWObj` instances, GTLD indices, `NlGCell` cells |
| road | 139-157 | `NlRoad`: header, `NlRoadSeg`, `NlRoadNode`, `NlRoadPoly`, `NlRoadVert`, `NlRoadMover`, and the packed vertex-index and polygon lists |
| route | 158-182 | `NlRoute`: checkpoint header and ten sections, the path-graph net (sections, points), four AI paths |
| MusyX | 6 project, 7 pool, 8 sample directory | `NlProj` (groups, SFX entries), `NlPool` (macro and table objects with their commands), `NlSdir` (the sample directory) |
| songs | 10-21 | `NlSong`: header, track slots and segments, region index and headers, channel map, the event streams as byte runs |
| samples | 9 | `NlSamples`: the extent only. The sample pool is streamed, never resident; `nl_samplebank.h` reads it (`NlSampleBank`, `NlSampleSource`: a sample directory word as a bank offset) |
| resource directory | the 183-entry tables in the data sections | `NlResDir` (`nl_data.h`) |
| player profile | the 0x810-byte Controller Pak note | `NlProfile` (`nl_save.h`): eleven record types, each block checksum checked natively (`nl_pak_block_checksum`) |
| ghost save | a Controller Pak note | `NlGhost`: the 88-byte header and the inflated frames |

How the bytes of each format are held: typed struct fields for the headers, records and tables; byte
buffers by design for the OBJS image data (texels and palettes) and for display lists with their vertex
pools; and byte runs for packed data whose structure is documented but not typed (song event streams, the
string text, the road's packed vertex-index and polygon lists, the sample pool).

## The second stage

Four formats are not final after `res_load`; the game parses them again with its own code. The final form
is what `nl_res_serialize` writes:

- **strings:** `lang_text_parse` adds the block address to the pointers of tables 0, 2 and 5 and fills the
  text context.
- **placement:** the venue loader makes the chunk table absolute (`res_chunks_init`) and relocates the WHDR
  entry pointers.
- **route:** `road_data_load` stores each section's point-array address in its record (the file holds a
  stale address there). The byte at +8 of each route section record is not reproduced by the loader:
  `road_graph_link_build` derives it from the checkpoint crossings, which need the road resource and the
  level set-up.
- **sample directory and project:** `audio_init` pushes the sample groups. `nl_audio_push_group` is the
  sample part of `sndPushGroup` (reference counts reset on the first push, the cartridge address set on a
  sample's first reference); the SFX entries' byte 9 becomes 0x1F.

The placement GTLD words become object pointers when the venue's objects are created, and the road and route
blocks pick up per-frame state (polygon marks, route node state). That is game state, not loading.

## How the game uses them

`res_load` (`game/memory/res_load.c`) takes the resource's heap block and fills it from the resources folder
by the method of the game's table: a raw copy, LZSS or DEFLATE (`res_block_fill`, `game/native/res_fill.c`).
The block then gets its native form:

- **OBJS containers.** After the original's fixup of the block (`res_slot_fixup`), `res_typed_attach`
  (`game/native/res_typed.c`) loads the file with `nl_res_load` at the block's address with the flags and
  mirror state of the original loader. The slot's tables (`model_tabs[slot].ptr`, `texture_tabs[slot].first`,
  `palette_tabs[slot].pal`) then point at the loader's `NlModel`, `NlTexture` and `NlPalette` arrays. The
  image chunk is the one home of the texel and colour bytes that the game draws into. The objects go when
  the slot loads again, the block is freed, or another resource is loaded over the block; a relocation
  (`first = 0`) makes them again at the new address.
- **Byte resources.** The language texts (0-5) and the MusyX data (6-8, the songs 10-21) are walked by
  offsets from their first byte, so their native form is the decoded file itself: `res_bytes_attach` makes
  a buffer of it the home of the block's bytes.
- **Fonts.** `game/native/font.c` makes the `NlFontMetrics` of a font block on first use and drops them when
  the block is freed or the font is loaded again.
- **Saves.** The profile code reads and writes a note through `NlProfile` (`nl_profile_parse`,
  `nl_profile_serialize`; `game/native/profile_view.h`) and checksums the serialized bytes.
- **Samples.** `hwInitSamplePlayback` and the PI request list (`game/memory/dma_list_next.c`) read the sample
  bank through `nl_sample_source_from_word` and `nl_samplebank_read`.

`loader_res_load` (`game/native/res.h`) loads a resource into a block of the native heap and registers its
objects at their N64 addresses in one call; the standalone test `res_test` of `tools/native/core_tests.sh`
uses it to load all 183 resources and compare the address map with the loaders' own.

## How the loaders are checked

`bash tools/loaders/test_standalone.sh [RESOURCES_DIR]` (default `Rush2049-Mac/Resources`) builds the loaders
with this test alone (`tools/loaders/test_standalone.c`: strict warnings as errors, AddressSanitizer and UBSan,
nothing of the game runtime linked) and loads every resource file. Every file must load; the formats the game
only copies must equal the file byte for byte at any base address; no pointer field or display-list address may
fail to resolve; an OBJS container must serialize to its file's size with every typed pointer inside the
block; and one resource loaded at two base addresses must serialize to streams that differ only in address
words. It prints one line per resource and ends with
`183 resources loaded and checked, 0 failures`; exit 0 iff all pass. `NL_TEST_DIR` names the build directory
(default a new `/tmp/nl-standalone.*`).

When the loaders were written they were compared with the decompiled game's own loaders, before the native
conversion: `tools/loaders/run_sessions.py` played the gate sessions with a hook (`tools/loaders/capture.c`)
that, after every `res_load` and every second-stage loader of the game, loaded the same file natively for the
same base address and relocation parameters, serialized it and compared every byte and the per-slot tables;
`NL_EXHAUSTIVE=1` added all 183 resources and every OBJS container under all twelve relocation parameter
sets against the game's own `res_slot_fixup`. Every load matched, except the route section byte above, which
the comparison masks (`route_mask` in `capture.c`). `tools/loaders/coverage.py` reports how many bytes of
each format are typed fields, image data, display lists or other byte runs.

## Not covered

- The Controller Pak file system (libultra notes and pages) is not parsed by the loaders: the profile and
  ghost loaders take the bytes of one note.
- The code images (the game image and the two overlays) are not shipped and have no native form.
- The data sections of the code images are loaded into the model by `load_data_section`
  (`game/native/data_section.h`); of their tables only the resource directory has a loader of its own.
