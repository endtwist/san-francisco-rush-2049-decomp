# 065 — Renderer lane: high-level F3DEX2 → Metal (phase 1 + phase 2)

**Phase 2 outcome (sec. 12–14).** The renderer now has a clean app API: gamecore
packs each interpreted frame into one blob (`rdl_pack_frame`, "RDLF" v1) and
`RHLERenderer.encode(frame, into:width:height:)` draws it into the app's render
pass (sec. 12). Other phase-2 changes:

- **Combiners:** one generated Metal function per combiner key (13 + copy +
  fill), 42 pipelines precompiled at start-up, pixel-identical to the uber
  shader on every pair. The uber shader stays as the fallback.
- **Textures:** a key-indexed LRU cache over the single resources folder
  (`textures/<KEY>.png`, `aliases.json`, any resolution).
- **Models:** per-object GLB substitution with the call's own MV/P/viewport; a
  GLB exported from the frame and drawn back matches it to max diff 1.
- **Object identity:** taken from the draw driver's own tables (track scene
  nodes + model records, the data the decompiled LOD select reads). This covers
  every object call in 11 pairs except one animated-flag frame, which falls
  back to the scan.
- **Object identity at emission time (sec. 15, newest):** the decompiled scene
  draw driver itself (func_8009F058 → 0x8009DD88 → 0x8009C8F0, all oracle-PASS
  C ports, production library, 0 stubbed callees) is replayed on each frame's
  RDRAM. It emits **exactly** the frame's object-call sequence, child-node LODs
  and both battle viewports included, on **11/11 pairs and 104/104 census
  dumps**. `rdl_emit_objmap()` turns the emitted bytes into the identity map:
  every object call of the matched frame is identified at emission. The
  animated-flag "scan fallback" is explained: it belongs to the older of the
  two gfx tasks in the dump (one flag frame earlier).
- **Near clipping:** F3DEX2.**NoN** does no near clipping, so the HUD 3D coins
  are now drawn.
- **Widescreen:** the phase-1 wedge came from the interpreter's own RSP clip,
  not from the game; it is fixed with `clip_x_scale`. The game-side
  scenery-mask parameter path is added and validated, and it now runs end to
  end: in the replay, the host decision reaches the ROM call site of 0x8009EBC0
  inside the decompiled func_8009F058, and at 16:9 the driver emits 217 object
  calls instead of 197 on race_t2_a (sec. 15).
- **Captures:** 6 new paired captures (battle split-screen, stunt, pause ×2,
  results ×2) are archived in `dumps/render/pairs`. All 11 pairs pass:
  MAE 2.3–6.1, edge r 0.87–0.95.

`gamecore/render/test.sh`: **ALL PASS**. Evidence level stays **V1**.

---

## Phase 1

**Outcome.** Rush 2049's frame display lists now run through a C interpreter
(`gamecore/render`) that produces a normalized draw list, and a Metal renderer
(`Rush2049-Mac/Sources/RenderHLE`, compiled but not called by the app) draws that
list offscreen. Five emulator frames were captured with the screenshot and the
RDRAM taken in the same frame callback: two menus, two races and the attract
race. For each one, the render matches the emulator frame structurally:

- same draws and textures;
- object-call sequence identical to an independent walker;
- textures byte-identical to the extractor's docs/062-keyed manifests;
- image MAE 4.2–6.1 / 255, edge correlation 0.89–0.95.

**Recommendation on RT64:** use it as a reference only, not as the renderer.
Write our own HLE renderer and study RT64 for the hard RDP details (sec. 2).

Evidence level: **V1** throughout (structural agreement with emulator frames and
independent tools; the renderer is a translation by design, docs/056 sec. 9:
"visual/structural equivalence ... not pixel identity").

![race, Track 2: emulator | RenderHLE | diff×4](065-race_t2_a.png)

## 1. What was built

| piece | path | role |
|---|---|---|
| DL interpreter | `gamecore/render/rdl_interp.c`, `rdl.h` | F3DEX2 command loop, RSP geometry stage, RDP state, batching into draws |
| TMEM + texture keys | `gamecore/render/rdl_tmem.c` | 4 KB TMEM emulation (LOADBLOCK dxt swaps, LOADTILE, LOADTLUT quadricated), per-tile decode, **docs/062 key** (SHA-256), Rice CRC |
| object index | `gamecore/render/rdl_obj.c` | OBHD scan → stream → (object name, LOD) |
| GBI helpers | `gamecore/render/rdl_util.c` | names, combiner/blender decoding |
| CLI | `tools/render/rdl_dump.c` | dump → `frame.json` + `verts.bin` + `tex/<KEY>.png`; `--census`; `--trace`; `--no-culldl` |
| Metal renderer | `Rush2049-Mac/Sources/RenderHLE/*.swift` (RHLE-prefixed, no call sites) | draw list → offscreen Metal; resources-folder texture substitution; object hide hook; any resolution; aspect |
| offscreen tool | `tools/render/rhle_render/main.swift`, `build_viewer.sh` | `rhle_render FRAMEDIR out.png [--size WxH] [--resources DIR] [--hide OBJ] [--aspect 16:9]` |
| paired capture | `tools/render/capture.py`, `tools/render/emu/` (private `/tmp/m64-render`, new `pair` command) | screen + RDRAM from the SAME frame callback |
| comparison | `tools/render/compare.py` | image metrics, texture vs manifest, object sequence vs `tools/content/framedl.py` |
| fixtures | `tools/render/pairs/*.bin.gz + .png` (9.7 MB) | the 5 paired captures |
| test | `gamecore/render/test.sh` | all of sec. 8; **ALL PASS** |

Run: `GC_BUILD_DIR=/tmp/render-build gamecore/render/test.sh`. The gamecore top-level
Makefile also picks up `gamecore/render/*.c` (all symbols are `rdl_*`; checked
with the gamecore CFLAGS). The app builds with RenderHLE present
(`swift build --scratch-path /tmp/render-build/spm`: Build complete). Nothing calls it.

## 2. RT64 evaluation (source read via `gh api` only; nothing cloned, built or run)

**Facts**

| question | finding |
|---|---|
| licence | MIT (repo `rt64/rt64`), plume RHI (`renderbag/plume`) MIT. Reuse is legally fine with the notice kept. |
| macOS / Metal | Yes: `CreateMetalInterface()` in plume (`plume_metal.cpp`). Shaders are HLSL compiled at build time with **prebuilt DXC binaries** (`src/contrib/dxc`, `dxc-macos`), then SPIR-V → SPIRV-Cross → MSL → `xcrun metal`. Needs SDL2 (`find_package(SDL2 REQUIRED)`), C++17, 17 submodules. About 2 MB of RT64-owned source (hle 682 KB, render 454 KB, gbi 171 KB, …). |
| drivable outside N64ModernRuntime? | **Yes.** `RT64::Application` takes a `Core` struct of raw pointers: RDRAM, DMEM/IMEM, the MI/DPC/VI registers, `checkInterrupts`. A host calls `interpreter->loadUCodeGBI(task.ucode, task.ucode_data, true)` and then `processDisplayLists(RDRAM, task.data_ptr, 0, true)` per gfx task, and `updateScreen()` per VI. That is exactly how Zelda64Recomp's `rt64_render_context.cpp` uses it (dummy DMEM/IMEM, VI register struct, empty interrupt callback). |
| does it know our microcode? | **Yes, exactly.** Our ucode text (0x80028CC0, 0x1390 B) hashes `XXH3 0x4C12DAE0534D7135` and the data (0x8002DDF0, 0x420 B) `0x3BE3FAD9073FEB78`. Both equal RT64's `F3DEX2_NON_FIFO_2_08` entry. The version string in RDRAM is `RSP Gfx ucode F3DEX.NoN fifo 2.08 Yoshitaka Yasumoto 1999`. |
| memory layout | RT64 reads RDRAM in mupen's **word-swapped** layout (`DisplayList` = two host u32). gamecore's mirror is **big-endian** (docs/041). Either RT64 gets a swapped shadow copy each frame (8 MB, or dirty ranges), or gamecore changes layout. Neither is free. |
| texture replacement | Texture packs keyed by RT64's own XXH3 TMEM hash or Rice CRC (`rt64.json` database). **Not** our docs/062 key, and not "one resources folder, file = key". |
| model replacement | README: "Model replacements. Details to be determined." **Not available.** |
| framebuffer effects / hi-res / widescreen | Strong: framebuffer tracking and reinterpretation, upscaling, ubershaders. Widescreen is "limited game support" and needs the extended GBI (`gEX*`) hints from the game side. |

**Recommendation: own implementation, RT64 as study reference (and optional dev oracle).**

1. The owner's two asset requirements (docs/056 sec. 9) are a draw → object/LOD
   mapping for GLB substitution and textures keyed per docs/062 in one resources
   folder. Both live at the draw-list level. RT64 has neither: model replacement
   is not implemented, and its texture hashing differs. Adding them means
   patching deep into RT64's deferred RSP/RDP pipeline, and that fork would then
   track upstream forever.
2. The game's GBI surface is tiny (sec. 3): 37 opcodes, 14 combiners, 9 render
   modes, 7 texel formats, no framebuffer effects, no LOADTILE, no BRANCH_Z, no
   MODIFYVTX. The prototype already reaches structural equality on menus and
   races (sec. 8). RT64's main strength, generality across hundreds of games and
   hard framebuffer tricks, buys little here.
3. RT64 integration has a real cost: the word-swapped RDRAM shadow, VI register
   emulation, SDL2, prebuilt DXC binaries in the build, C++17 inside a SwiftPM app.
   Rough estimate: 2–3 weeks to first frames, plus an open-ended fork for the
   asset features. Our own path: phase 2 (sec. 10) is about 2–3 weeks to wire
   live, then per-feature work.
4. What to take from RT64 (MIT, cite in code): its TMEM loader rules, the colour
   conversion formulas, the combiner/blender edge cases, and the depth handling
   (decal, prim depth). If an exact disagreement ever appears that the emulator
   frames cannot settle, a dev-only RT64 harness fed from our dumps (same
   `Core` pattern as Zelda64Recomp) is the right oracle. It stays outside the app.

## 3. What the game actually sends (census)

Full tables: [065-f3dex2-census.md](065-f3dex2-census.md). The census covers
**218 frames** (both double-buffered DLs of 109 dumps): 44,297 draws, 328,212
triangles, 15,896 texrects, **0 interpreter errors, 0 unknown opcodes**.

- **Opcodes executed (37):** VTX, CULLDL, TRI1, TRI2, TEXTURE, POPMTX,
  GEOMETRYMODE, MTX, MOVEWORD (segment 6, numlight 2, fog 8, clip 4, perspnorm 14),
  MOVEMEM (viewport 8, light 10), DL / ENDDL (push and branch), SPNOOP, RDPHALF_1/2,
  SETOTHERMODE_L/H, TEXRECT, the 4 syncs, SETSCISSOR, SETPRIMDEPTH, LOADTLUT,
  SETTILESIZE, LOADBLOCK, SETTILE, FILLRECT, fill/fog/blend/prim/env colours,
  SETCOMBINE, SETTIMG/ZIMG/CIMG.
  **Never seen:** G_BRANCH_Z, G_MODIFYVTX, G_QUAD, G_TEXRECTFLIP, G_LOADTILE,
  G_RDPSETOTHERMODE, G_MV_MATRIX, G_DMA_IO, G_LOAD_UCODE. The interpreter still
  implements most of them, per gbi.h, untested.
- **Combiner keys: 14.** The top five are:

  | share | formula | used for |
  |---|---|---|
  | 24% | `(T1−T0)·LOD+T0 \| CMB·SHADE` | mip-mapped world |
  | 21% | `T0·PRIM` | HUD font |
  | 21% | `T0·SHADE \| CMB·PRIM` | objects |
  | 10% | `T0·SHADE` | — |
  | 9% | `T0·PRIM` (both cycles, alpha = T0·PRIM) | — |

  The rest include `(PRIM−ENV)·T0+ENV` (car SHEEN, texgen), shade-only,
  prim-only and `(ENV−PRIM)·T0+PRIM`.
- **Render modes (othermode L): 9.** All are the
  `FOG·SHADE_A + IN·(1−A)` / `IN·IN_A + MEM·(1−A|MEM_A)` family (opaque, xlu,
  decal z_mode 3, no-z HUD), plus FILL.
- **Othermode H: 16** (cycle type, filter, TLUT, LOD). **Geometry modes: 5**:
  only `ZBUF|SHADE|CULL_BACK|FOG|SMOOTH`, + `LIGHTING|TEXGEN` for SHEEN, + HUD variants.
- **Texel formats: 7.** CI4 and CI8 (RGBA16 TLUT), I4, IA8, RGBA32, RGBA16, I8.
- **Mip-mapping is real:** 2-cycle `G_TL_LOD`, chains of up to 6 tiles in one
  LOADBLOCK. Level 0 is often duplicated as tile 1 so magnification blends a
  level with itself.
- **No framebuffer effects in any captured frame:** each frame has 2 SETCIMG
  (z-clear fill into the z buffer, then the colour buffer), and no texture is
  sourced from a colour or depth image.

**Corrections to earlier notes.** The microcode is stock, so standard gbi.h
semantics apply everywhere.

- doc 038's "custom" TEXRECT layout and "siz=2 = 4-bit" are standard GBI read
  differently: w0 = lrx<<12|lry, w1 = tile|ulx<<12|uly, with E1/F1 carrying
  s,t / dsdx,dtdy. CI strips are loaded as 16-bit and rendered as 8-bit.
- `EE` is G_SETPRIMDEPTH, not a prim colour. The lime sphere was `FA` (prim) × texel.
- doc 039's "DE01 = UV scroll" is the standard G_DL no-push branch (docs/050 finding 4).

## 4. Design: interpreter → normalized draw list → Metal

### 4.1 Interpreter (gamecore, C, platform-independent)
- **Input:** the big-endian RDRAM mirror + gfx OSTask (`data_ptr`). Two tasks are
  double-buffered (0x80156BF0 / 0x80156C70, DLs at 0x80062390 / 0x80073D50, matrix
  pools 0x80058xxx / 0x8006Axxx, framebuffers 0x807DDA00 / 0x807BB3C0).
- **Displayed frame:** the VI shows the buffer the *previous* task finished. The
  frame matching a same-callback screenshot is the task whose colour image
  equals the VI context framebuffer word at 0x80030A44 (V1: true in every pair;
  picking the other task raised MAE from 6.2 to 10.1 on race_t1_a). In the app
  the renderer simply draws the task it is handed, and presents on the
  osViSwapBuffer shim (docs/060).
- **RSP stage:**
  - row-vector s15.16 matrices; MV stack of 32; F3DEX2 G_MTX param flip
    (`p ^ G_MTX_PUSH`), pre-multiply.
  - P holds projection × camera rotation (`DA380007` load, `DA380005` mul); MV holds
    object × camera translation (`DA380003` + `DA380000` push-mul per object, `D8` pop).
  - Vertex buffer 64 slots (32 used).
  - Lighting: normals transformed by MV, 1 directional light + ambient
    (`MOVEWORD numlight`, `MOVEMEM` lights at (n+2)·24).
  - Texgen: sphere map from the transformed normal. Scale calibrated so n.x ∈ [−1,1]
    spans `scale/64` texels (libultra `gSPTexture((w−1)<<6)` convention); checked
    on the CARnSHEEN layers.
  - Fog: shade alpha = clamp(z/w·fm + fo).
  - Clip codes drive G_CULLDL. Triangles entirely outside one plane are dropped.
  - Back-face culling uses the NDC winding (front = CCW).
- **Viewport:** `MOVEMEM idx 8`. Positions are emitted twice: N64 clip space, and
  framebuffer-normalized clip (`pos`, linear in clip, so perspective survives),
  with the framebuffer size from the frame's first full scissor (320×220).
- **RDP state** tracked per draw: othermode H/L, combiner words,
  prim/env/fog/blend/fill colours, prim LOD/depth, scissor, colour/z image, and
  all tiles sampled. That is 2 tiles, or the whole mip chain (`level+1`, ≤ 8) with G_TL_LOD.
- **Batching:** a new draw starts on any state change, on a kind change
  (tris / texrect / fillrect), or when the attributed object changes.
- **Output** (`RdlFrame`): vertices (clip, fb-clip, world-ish, texel ST, RGBA),
  draws, unique textures (RGBA8 + key + provenance), objects, the object-call
  sequence, and stats/census counters. No allocation or I/O beyond `malloc`.
  `--trace` prints every executed command with draw index and call depth.

### 4.2 Combiner → shaders
- **Prototype:** a single MSL "uber" fragment function evaluates the two-cycle
  `(A−B)·C+D`, colour and alpha, from per-draw selector uniforms. It covers all 14
  census keys plus every gbi.h input (noise/K4/K5/SCALE map to 0/1 for now).
- **Shipping:** generate one specialised MSL function per **(combiner w0/w1,
  cycle type, TLUT/texlod bits, alpha-compare/cvg mode)** key. The census gives
  the closed set (14 combiners × a handful of modes; well under 100 pipelines).
  Compile them at build time into the app's metallib; the uber shader stays as a
  runtime fallback for a key never captured, and logs it. No runtime shader
  compilation, so no hitching.

### 4.3 Blender → blend state

| final-cycle formula | FORCE_BL | Metal |
|---|---|---|
| `IN·A + MEM·(1−A)` | yes | src α / 1−src α |
| `IN·A + MEM·(MEM_A\|1)` | yes | src α / one |
| `… + MEM·0` | yes | src α / zero |
| any `MEM` operand | no (AA opaque, `C8112230`, `C8113278`) | opaque write of P; edge AA → MSAA instead |
| no `MEM` operand | – | evaluated in the shader, opaque |

- **Cycle 0 of two-cycle mode** (`FOG·SHADE_A + IN·(1−A)`) is evaluated in the shader.
- **Alpha compare:** `ac=1` compares against the blend colour alpha.
  `ALPHA_CVG_SEL` without FORCE_BL (texture-edge cut-outs) becomes a discard at 0.5.
  Copy mode also discards at 0.5.
- **Depth:**
  - z_cmp → `lessEqual`; z_upd → write.
  - z_mode 3 (decal) → negative depth bias.
  - ZSRC prim → fragment depth = prim_z.
  - Fill rects into the z image are depth clears (skipped as colour).
- **Not modelled yet:** coverage / VI anti-alias and the divot filter, dither,
  noise, chroma key (unused by the census), LOD fraction for detail/sharpen
  (unused).

### 4.4 TMEM → texture cache
The emulated TMEM is authoritative. The renderer never decodes from a texture
program address, because programs are patched at runtime (sec. 9).

- At draw time each sampled tile is decoded from TMEM into an RGBA8 image with
  the docs/062 effective size and address mode, and keyed.
- An identical (tile state, load serial) pair hits a small decode cache.
- Textures are deduplicated by key.
- In the shipping renderer, the Metal texture cache is keyed by the docs/062
  key, so a decode happens only on a new key. It is LRU-bounded.
- Mip chains become per-level textures. The shader selects levels by LOD
  computed at **native** resolution: texels per 320-px-frame pixel, so hi-res
  output does not shift mip selection. The level then follows the RDP
  `floor(log2)` / fraction rule.

### 4.5 Rectangles
TEXRECT and FILLRECT become two screen-space triangles in framebuffer pixels.
In copy/fill mode the bottom-right edge is inclusive and copy-mode dsdx is /4.
s,t come from E1, dsdx/dtdy from F1.

## 5. Single resources folder
docs/056 sec. 9: one folder, no ROM step, no override layer. Proposed layout,
read by the platform layer:
```
Resources/
  data/<resource-id>.bin         game data resources served behind the resource loader 0x80097164 (owned by the data lane)
  textures/<KEY>.png             docs/062 key, any resolution  (RenderHLE: RHLERenderer.resources)
  textures/aliases.json          many keys -> one file (animated / per-frame textures, sec. 9)
  models/<OBJNAME>[_LOD<n>].glb  per-object meshes (sec. 6)
```
- The renderer samples a substituted texture in the **original texel space**:
  ST stays in the source texel grid and the image just has more pixels. Hi-res
  packs therefore need no UV changes.
- Demonstrated: `--resources DIR` replaced 6 textures of the Track 2 grass/tree
  object by key, with the game's own tiling/mirroring kept.

![texture substitution by docs/062 key (left) and object hide by OBHD name (right)](065-substitute-and-hide.png)

## 6. Texture keys and per-object model substitution

**Texture keys.** gamecore/render implements the docs/062 key verbatim. The
spec is in the C reference `tools/content/texkey.c` / `rdp.decode_tile`; it was
read, not copied, and docs/062 itself was not yet in docs/. The key is SHA-256
over:

- the magic, fmt, siz, the effective w/h, effective mode_s/mode_t, and the TLUT type;
- the sampled texel values, with mask/mirror applied and the odd-row swap undone.
  Foreign or unloaded TMEM words count as 0;
- for TLUT textures, the palette entries.

The texture PNGs are written as `tex/<KEY>.png`. **Verified:** every key the
renderer produced that also appears in a tools/content manifest has identical
dimensions and RGBA. That is Track 2: 30/30, Track 1: 5/5. Over all `assets/`
manifests, 112/177 (race_t2), 20/62 (race_t1) and 402/453 (attract) of the
frame's keys exist. The rest are HUD, font, smoke and menu textures that no
extractor exports yet. Rice CRC and source address are also recorded per
texture for cross-reference.

**Object mapping (V1).**
- The interpreter indexes every OBHD record in RDRAM: name + up to 4 LOD streams
  with switch distances.
- A G_DL into an indexed stream tags the draws below it with (name, LOD slot).
- With `--no-culldl`, the C object-call sequence equals the independent Python
  frame walker (`tools/content/framedl.py`) **call for call** in all 5 pairs
  (13 / 17 / 143 / 200 / 161 calls).
- `--hide NAME` proves the attribution visually: hiding CAR3FRAME1 removes
  exactly the car body.

**Substitution design.**
- For a draw tagged (OBJ, LOD), the renderer skips the game's triangles for that
  object call. It draws `models/OBJ_LOD<n>.glb` (or `OBJ.glb`) instead, with the
  **same MV/P** captured at the call, so the game's transforms, culling, LOD
  choice and far-object scaling are kept.
- Materials take the game's combiner/render mode unless the GLB overrides them.
- Instances repeat calls with a new MV. The renderer batches them as Metal
  instanced draws.
- In the shipping path the object identity comes from the decompiled draw driver
  (track_render 0x800992AC / object draw), which knows the record it draws. The
  OBHD scan is the prototype's stand-in and is labelled as such in `rdl_obj.c`.
- Wheels (`WHEELWHEEL1_LOD`), SHEEN layers and HUD 3D icons (coins) are separate
  objects in the census, so each can be substituted on its own.

## 7. Hi-res and widescreen
- **Hi-res:** positions are framebuffer-normalized, so any target size works.
  `--size 1280x952` renders the same 303 draws (`065-race_t2_a-1280x952.png`).
  Point- vs bilinear-filtered tiles follow the game's othermode, and LOD stays
  native.
- **VI stage:** the emulator shows the 220-line framebuffer as 476 lines + 4 black
  lines in 640×480. The best fit over scale/offset is exactly 476, offset 0.
  `compare.py` models that; the app's presenter should take it from the VI
  registers (docs/060 VI shim).
- **Widescreen:** `--aspect 16:9` widens the 3D view and keeps 2D at a centred 4:3.
  The prototype shows the real limit: geometry outside the 4:3 frustum is
  missing (black wedge at the right).
  - The DLs' G_CULLDL boxes can be re-tested against a wider frustum by the
    renderer (`--no-culldl`).
  - The game's **own CPU-side culling** in the decompiled track/object draw code
    (track_render, instance streaming) also drops objects. It must take the
    widened frustum as a host parameter in the C port. That is a gamecore change
    owned by the track/world lane, and the same mechanism the GLB path needs.
  - HUD elements should be anchored to the left/right edges using the decompiled
    HUD layout (gamecore/hud), not by stretching rects.

![16:9 from a 4:3 frame (phase 1): geometry outside 4:3 missing](065-widescreen-16x9.png)

**Phase 2 correction:** on this frame the missing wedge was **not** game-side
culling. It came from the interpreter's own off-screen triangle rejection and
G_CULLDL against the 4:3 x planes, and `RdlParams.clip_x_scale` removes it
completely. The game-side part is real but small: the per-stretch scenery
mask. See sec. 13.4.

## 8. Validation (V1)

**Method.** `tools/render/capture.py` drives a private mupen64plus copy
(`/tmp/m64-render`, glide64mk2). Its `pair` command writes the screen *and*
RDRAM inside **one frame callback**. The older tools/content captures put shot
and dump one or more frames apart, which showed up as a 0.3 s clock mismatch
and "missing" HUD coins. Each pair is interpreted, rendered at 640×476 (+4 black
lines), and compared:

| pair | draws | tri | rect | tris | tex | objs | culldl | MAE | PSNR | edge r | obj calls == py | tex == manifest |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| menu_after_start (START GAME) | 98 | 17 | 79 | 767 | 46 | 5 | 0/0 | 4.61 | 25.4 | 0.945 | 13 ✓ | – |
| menu_tracksel (SELECT TRACK) | 108 | 21 | 85 | 2739 | 58 | 10 | 0/0 | 6.11 | 24.3 | 0.928 | 17 ✓ | – |
| race_t1_a (Track 1, off-road) | 120 | 45 | 73 | 362 | 62 | 12 | 32/39 | 4.75 | 25.9 | 0.885 | 143 ✓ | 5/5 |
| race_t2_a (Track 2) | 304 | 229 | 73 | 1184 | 177 | 33 | 20/33 | 5.17 | 24.8 | 0.893 | 200 ✓ | 30/30 |
| boot_8s (attract race, 8 cars) | 409 | 397 | 10 | 2157 | 453 | 30 | 25/41 | 4.23 | 27.6 | 0.931 | 161 ✓ | – |

![START GAME menu](065-menu_after_start.png)
![attract race](065-boot_8s.png)
![SELECT TRACK](065-menu_tracksel.png)
![Track 1](065-race_t1_a.png)

**Remaining visible differences.**
- **Glide64 reference artefacts.** Glide filters copy-mode texrects at 2×: the
  menu circuit traces pick up light outlines from the white RGB of alpha-0
  texels. With point sampling, as the othermode requests, real hardware would
  not do this. Track-overlay lines also come out thicker. This is why the
  menus' MAE is not lower.
- **Missing VI anti-alias/divot,** so edges are slightly harder.
- **SHEEN reflection pattern** differs in detail: texgen uses world-space normals.
  The exact ucode lookat transform is not pinned down yet.
- An LLE reference (angrylion / parallel-RDP) would remove the plugin artefacts
  from the reference. Phase 2 should capture a few frames with one if a
  pixel-closer bar is wanted.

**Bugs the comparison caught and fixed:**
1. Metal vertex stride: `float4` alignment made the vertex 48 B instead of 40 B.
2. Mip chains: the road's double yellow line rendered single until G_TL_LOD
   tile selection was added.
3. Texgen scale off by 32×: the car reflections were missing.
4. Wrong gfx task picked: off by one frame against the screen.

## 9. Edge cases
- **Runtime-patched texture programs:** the game rewrites SETTIMG inside
  texture programs per frame. Track 2 program 0x8028C578 points to 0x80224750
  in one session and 0x80224F30 in another, mip-chain frames 0x7E0 apart: an
  animated texture. Keys are taken from TMEM at draw time (correct). For
  substitution the extractor should emit `aliases.json`, mapping each frame's key
  to one replacement (or per-frame files).
- **Bay water / water TMEM rewrites** (13 textures rewritten per frame, docs/040
  A.4.10): same mechanism. Every animation frame is a distinct key. The texture
  cache must evict per-frame keys quickly (LRU on last-used frame), and aliasing
  gives substitution one asset per water layer. Long term, the decompiled water
  animator names the logical texture it updates.
- **DE01** is the standard G_DL branch (no push). The interpreter follows it, so
  the trolley-wire and road-marker blocks it skips are not drawn, as on hardware.
  33 branches per race frame.
- **Far objects scaled toward the eye** (docs/053, MV·k): this changes only depth.
  The z buffer is per-draw consistent, but a GLB substitute must use the same
  scaled MV (it does, since it takes the call's MV).
- **3D HUD objects** (coin icons next to "0/8", minimap blips) are ordinary 3D
  draws with object names. They match once the pair is exact (race_t2_a).
- **Framebuffer effects:** none in 218 frames. Keep a detector (a texture source
  inside a colour/depth image, or more than one CIMG) that logs. Pause or
  results screens may differ; capture them in phase 2.
- **CULLDL with all-invalid vertices** is treated as not culled, which is safe.
- **Lights** are re-sent per object; SHEEN uses LIGHTING + TEXGEN. Only 1
  directional light was seen.

## 10. Integration plan (phase 2, not done here)
1. `gcb` exposes the gfx task (data_ptr, ucode) and the VI framebuffer at the
   osViSwapBuffer / osSpTaskStart shims (docs/060). It calls `rdl_run_frame` on
   gc_rdram (big-endian, as the interpreter expects). The CLI takes under 30 ms
   wall per frame on the heaviest pair (attract race, 409 draws), including the
   8 MB dump load, two task walks and the OBHD scan; the in-app path has none of
   those and is not optimised yet.
2. RenderHLE moves from offscreen to the app's MTKView. Persistent buffers: a
   vertex ring buffer, a key-indexed texture cache and pipeline caches. The
   uber shader is replaced by the generated combiner functions (sec. 4.2).
3. The renderer replaces the current mesh/scene renderer for in-race and menu
   frames once gamecore produces DLs itself. The DL builders are game code, not
   yet ported: until then the app keeps its stand-in renderer (docs/061 sec. 5).
4. Resources folder (sec. 5): texture lookup by key now, GLB substitution per
   sec. 6 next.
5. Validation stays V1 frame equality: same pair method, on frames produced by
   gamecore's own DL builders versus the emulator at the same state.

## 11. Open items
- Object identity from the decompiled draw driver instead of the OBHD scan.
- Exact texgen lookat path; LOD detail/sharpen; VI AA/divot; dither/noise.
- Generated combiner library and pipeline precompile (sec. 4.2).
- `aliases.json` for animated textures (extractor lane, docs/062 owner).
- Widescreen culling parameter in the track/object draw ports.
- Capture pause, results, battle and stunt HUD frames as pairs, plus one LLE
  reference pair.
- Interpreter paths implemented but never exercised by the game (BRANCH_Z,
  MODIFYVTX, LOADTILE, TEXRECTFLIP): keep them, but they carry no evidence.

**Phase 2 status of these items:** see sec. 14.

---

# Phase 2

## 12. App API

The seam between gamecore (C) and the app (Swift) is **one contiguous blob per
frame**. Swift never imports C headers or reads JSON for this.

```c
/* gamecore side (gamecore/render/rdl.h) */
RdlParams p = { gc_rdram, 0x800000, task_data_ptr,
                /*build_objects*/ 1,            /* draw-driver tables (default identity) */
                /*decode_textures*/ 1, 0, NULL, 0,
                /*clip_x_scale*/ rdl_host_clip_x_scale(),   /* widescreen, 1 = N64 */
                NULL, 0, 0 };
RdlFrame f;  rdl_run_frame(&p, &f);
uint8_t *blob; size_t len;  rdl_pack_frame(&f, &blob, &len);   /* "RDLF" v1, layout in rdl_pack.c */
rdl_frame_free(&f);         /* hand blob/len to Swift, free() after */

RdlHostView v = { aspect, /*scenery_force_all*/ 1 };  rdl_set_host_view(&v);  /* once per resize */

/* emission-time identity (sec. 15), when gamecore runs the scene driver natively:
 *   u32 a = *(u32*)0x801497C8 before the per-view func_8009F058 loop, b = after */
static RdlObjMapEntry m[4096]; uint32_t amb;
p.objmap = m; p.no_scan = 1;
p.nobjmap = rdl_emit_objmap(gc_rdram, 0x800000, gc_rdram + (a & 0x7FFFFF), b - a, m, 4096, &amb);
/* 0x8009EBC0 call site (func_8009F058): rdl_host_scenery_cull_rom(vp, eye, 0) */
```

```swift
// app side (Rush2049-Mac/Sources/RenderHLE)
let r = RHLERenderer(device: dev, colorFormat: .bgra8Unorm, depthFormat: .depth32Float,
                     sampleCount: 1, resources: resourcesFolder)!   // builds the library, precompiles all pipelines
r.config.aspect = Float(w) / Float(h)                               // 3D widened, 2D centred 4:3
r.config.hiddenObjects = []; r.config.substituteModels = true
// per frame, inside the app's render pass (attachments in the formats above):
let frame = try RHLEFrame(packed: Data(bytesNoCopy: blob, count: len, deallocator: .free))
r.encode(frame, into: encoder, width: w, height: h)
// tools / tests:  r.render(frame, width:, height:) -> [UInt8] RGBA8
```

| type | role |
|---|---|
| `RHLEFrame` | parsed RDLF blob: draws (full RDP state), vertices (40 B), textures (docs/062 key + decoded RGBA), objects (name, record, provenance `source`: 3 emission / 2 driver tables / 1 scan, `fromDriver`, `fromEmission`), object calls (MV, P, viewport, fog, lights) |
| `RHLERenderer` | pipelines, `encode`, `render`, `stats`, `config` (aspect, hidden objects, model substitution, `useGenerated`) |
| `RHLETextureCache` | `renderer.textures`: key → MTLTexture, LRU (`maxResident`, `maxIdleFrames`), resources lookup |
| `RHLEModelLibrary` | `renderer.models`: `models/<OBJ>_LOD<n>.glb` / `<OBJ>.glb`, lazy, cached |
| `renderer.resources` | set the single resources folder at run time (re-indexes textures and models once) |

- **Threading and in-flight frames:** the renderer copies the vertices into a
  3-deep ring of shared buffers, so up to 3 frames may be in flight. Call
  `encode` from one thread.
- **Presentation:** the renderer draws the task it is handed. Which task is
  displayed (the VI origin) is the osViSwapBuffer shim's job (docs/060).
- **Not done here:** the app call site. docs/061 sec. 5 still uses its own
  stand-in renderer, and GameCoreBridge (`gcb.h`, app lane) has to expose
  `rdl_pack_frame` for the task at the gfx-task shim. RenderHLE compiles inside
  the app target (`swift build`: Build complete) and is not called yet.

## 13. Phase 2 work

### 13.1 Generated combiner shaders + precompiled pipelines

`tools/render/gen_combiners.py` reads the census pipeline keys and writes
`RenderHLE/RHLECombinersGen.swift`. The keys come from
`rdl_dump --census OUT.md …` → `OUT.md.keys.tsv`, one row per (combiner w0,
w1, cycle, render mode, kind).

- **Functions:** one fragment function per (w0, w1, cycle) with the
  `(A−B)·C+D` terms inlined. The generator uses the uber shader's selector
  tables, so the output is identical by construction, and each function only
  fetches the texels it reads. Copy and fill modes share `rhle_fs_copy` /
  `rhle_fs_fill`. Alpha compare, the blender cycle 0 (fog) and the final
  blender are one shared tail (`rhle_finish`).
- **Pipelines:** the generator also lists the census pipelines (function ×
  blend kind; the kind uses the same rules as `RHLERenderer.blendKind`).
  `precompile()` builds those (19), their GLB-vertex variants, and the 4 uber
  pipelines: **42 pipelines** at renderer creation. That takes 60–110 ms with a
  warm Metal shader cache (2.4 s cold, first run on a machine). Nothing
  compiles during play.
- **Census over 230 frames** (all dumps + 11 pairs, 46,779 draws): 13 combiner
  functions.
- **Fallback:** a key outside the table uses `rhle_fs` (uber) and is listed in
  `stats.uberKeys`.
- **Test:**
  - every draw of all 11 pairs hits a generated function (0 uber draws);
  - each render is **pixel-identical** to the uber render (max diff 0);
  - `RHLECombinersGen.swift` is checked as current for the census, so a new
    capture with a new key fails the test until the file is regenerated.

### 13.2 Object identity from the decompiled draw driver

**Finding:** every object this game draws is a **track scene node**. That
covers track pieces, sky, cars, SHEEN layers, wheels, smoke, coins, HUD 3D
icons, flags and the menu's 3D buttons. Each node is a 0x44-byte record at
0x8012E700. Its model id at +0x14 selects a 0x58-byte model record in the
tables at 0x801161F4, and that record is the OBHD record: name at +0, level DL
at +0x20+16k.

The decompiled LOD select (gamecore/track `trk_node_lod_select`, 0x8009C8F0
front half, DLLOD-validated, docs/044) reads exactly these tables to choose the
stream it emits. `rdl_driver_track_objmap()` walks the same data, with the
constants from `track_render.h`, and returns stream → (record, level). That is
the default identity: `build_objects = 1`. No RDRAM pattern scan is involved.

- **Coverage:** all calls in all 11 pairs come from the driver tables, except
  one call in race_t2_a with `--no-culldl`: `F1FLAGG31`, an animated flag
  frame that no scene node references in that frame. That call falls back to
  the OBHD scan (`build_objects = 3` in the tools, provenance `scan`, removal
  item in sec. 14).
- **Levels:** for every attributed call, `--driver-check` runs the decompiled
  LOD select on a private RDRAM copy:
  - every call agrees with the LOD select run for its viewport's camera,
    except the wheel and SHEEN calls (5 per car in view);
  - those are child nodes, whose parent-relative depth ≥ 1 case is not
    decompiled (docs/044);
  - in battle the second viewport's calls agree with camera 1;
  - the test asserts that every disagreeing call is a wheel or SHEEN call.
- **Cross-check:** the call sequence still equals the independent Python OBHD
  walker on all 11 pairs.
- **DL emission:** the emission tail of 0x8009C8F0 is not decompiled (track
  lane). When it is, it should hand (stream, record, level) to the renderer at
  emission time (`RdlParams.objmap`, same `RdlObjMapEntry`).

### 13.3 Per-object GLB substitution

`RdlObjCall` records the RSP state each object call ran with: MV, P, viewport,
fog mul/ofs, geometry mode, lights and lookat. Batches split at call edges, so
`[first_draw, first_draw + ndraws)` is exactly that call. The draw counts did
not change on any pair.

For a call whose object has `models/<OBJ>_LOD<n>.glb` or `models/<OBJ>.glb`:

- the renderer skips the call's draws and draws the GLB with
  `F · Pᵀ · MVᵀ` (F = the interpreter's framebuffer viewport map), so the game's
  transform, culling, LOD choice and far-object scaling are kept;
- each primitive uses the render state of the call's draw named by material
  extras `rhle_draw` (default 0): combiner, blend, depth, scissor and fog;
- TEXEL0/1 = baseColorTexture, SHADE = COLOR_0, or lit by the call's lights
  when the GLB has NORMALs and the draw used G_LIGHTING, × baseColorFactor;
- fog alpha follows the RSP formula.

Reader: glTF 2.0 binary, node hierarchy (matrix/TRS), float or normalized
accessors, indices, embedded or sibling PNG.

- **Exporter (round-trip fixture):** `rdl_dump DUMP --export-glb OBJ OUT.glb`
  writes the game's own geometry of the first call. The positions go back to
  object space via MV⁻¹, the textures are the decoded TMEM images, and the UVs
  are in their normalized space.
- **Test:** CAR3FRAME1 + TRACK2L25625 + SKYSKY exported from race_t2_a and drawn
  back through `models/` reproduce the frame to **max diff 1/255**, with 3 calls
  substituted.
- **Demo:** the same car GLB tinted and scaled ×1.25 through its node:

![GLB substitution: original | modified GLB drawn with the game's transform](065-p2-glb.png)

### 13.4 Widescreen: interpreter clip vs game culling

There are two independent culling stages.

1. **RSP frustum (interpreter).** `RdlParams.clip_x_scale = (W/H)/(4/3)`
   widens the x planes for G_CULLDL and for off-screen triangle rejection.
   - race_t2_a at 16:9: the black wedge in the right edge region goes from
     **5,638 px to 0 px**.
   - The 4:3 output does not change (`clip_x_scale` 0/1 = N64).
2. **Game-side, CPU (per-road-stretch scenery mask 0x8009EBC0).**
   - The ROM function already takes a "force all" argument
     (`trk_scenery_cull(vp, eye, force_all)`).
   - `RdlHostView {aspect, scenery_force_all}` plus the wrapper
     `rdl_host_scenery_cull(vp, eye)` (`gamecore/render/rdl_hostcull.c`) are
     the parameter path. *(Corrected in sec. 15: the ROM caller is
     func_8009F058, not the scene walker, and it passes 0; the call site uses
     `rdl_host_scenery_cull_rom(vp, eye, 0)`.)*
   - **Validated on 3 dumps:**
     - host 4:3 reproduces the frame's own mask exactly (81 / 88 / 93 masked
       nodes);
     - host 16:9 enables all scenery (0 masked).
   - **Size of the effect** (`rdl_dump --aspect 16:9 --ws-audit`): 1–5 masked
     scenery nodes per race frame have their origin inside the 16:9-only part
     of the frustum (race_t1_a 1, race_t2_a 2, pause_a 5).
3. **Nothing else** view-dependent was found on the CPU side. The matrix
   builders' |d| ≥ 2048 cull is distance-only (docs/044).

![16:9: 4:3 RSP clip (left) vs clip_x_scale (right), race_t2_a](065-p2-widescreen.png)

### 13.5 F3DEX2.NoN: no near clipping (bug fixed)

**Bug:** the HUD 3D coin icons were missing in stunt_a.

**Cause:** their vertices are in front of the near plane (z/w ≈ −24), and the
interpreter rejected triangles fully outside the near plane. The microcode is
**F3DEX2.NoN**, "no near clipping", so the RSP does not do that.

**Fix:**

- the interpreter ignores the near code for rejection and G_CULLDL;
- the renderer sets `MTLDepthClipMode.clamp`, so near-plane geometry gets its
  depth clamped the way the RDP clamps z.

**Effect:**

| pair | change | MAE |
|---|---|---|
| race_t1_a, race_t2_a | +2 draws: the HUD coins | race_t2_a 5.17 → 4.96 |
| battle_a | +136 triangles | 2.96 → 2.27 |
| stunt_a | coins drawn | 4.98 → 4.84 |

### 13.6 Texture cache + resources folder

`RHLETextureCache`:

- one MTLTexture per **docs/062 key**, kept across frames, LRU by the frame it
  was last used in (default 600 idle frames, 4096 resident);
- the resources folder is indexed once (`textures/*.png`,
  `textures/aliases.json`);
- resolution order per key: `<KEY>.png` → alias → TMEM-decoded texels;
- replacements are sampled in the **original texel space** (divided by the
  key's decoded w/h), so any resolution works without UV changes;
- replacements larger than the original get a Metal mip chain. The N64 mip
  chain itself is still the game's tiles.

PNGs are decoded exactly: straight alpha, no colour management. The earlier
CoreGraphics premultiply path changed low-alpha texels by up to 50/255 and is
now only a fallback for paletted PNGs.

**Tests:**

- `tools/render/make_test_pack.py` builds the packs;
- a same-resolution pack of all 179 race_t2_a textures, one through
  `aliases.json`, is pixel-identical;
- a ×4 nearest-upscaled pack at 1280×952 loads every key, MAE 2.17. The
  difference is bilinear filtering of the blocky ×4 pack.

### 13.7 Blender, translucency, fog, depth, texgen, LOD

**Blender and translucency** (sec. 4.3 mapping unchanged). It is now exercised
by:

- the pause menu's translucent panel (pause_a/b, MAE 3.8);
- the results flow's name-entry panel over the race (results_a/b, 4.5);
- smoke and coin glow (`IN·IN_A + MEM·(1−A)` FORCE_BL).

The opaque AA modes (`MEM·MEM_A` without FORCE_BL) write P.

**Depth:**

- `z_cmp` → lessEqual, `z_upd` → write;
- decal → negative bias;
- ZSRC prim → fragment depth;
- z-image fill rects are skipped;
- NoN → depth clamp (sec. 13.5).

**Fog:** the RSP formula `clamp(z/w·fm + fo)` (|w| behind the eye). The GLB
path uses the same formula.

**Texgen/lookat:**

- the game sends both lookat vectors per object (MOVEMEM 0x0A at offsets 0 and
  24, 4 per frame in boot_8s);
- the interpreter dots them with the MV-transformed normal, which is the
  GLideN64 / Glide64 rule;
- s, t = (l + 1)·512·32 before the G_TEXTURE scale; linear texgen uses acos.

No further change: the remaining SHEEN detail difference has no ground truth
beyond Glide64's own HLE.

**LOD detail/sharpen:** 0 draws in 230 frames. It is not modelled and not
guessed; draws using it are counted in `stats.unmodelled`.

### 13.8 More paired captures (archived)

The `phase2` and `results` commands of `tools/render/capture.py` use the
private emulator copy `/tmp/m64-render`.

- Savestates were copied from the battle/modes/race lanes and are archived in
  `dumps/render/states/`.
- Pairs are archived in `dumps/render/pairs/` (`*.bin.gz` + `.png`, 22 MB with
  the states).
- **Results:** player_race.st with laps-to-win 1 and the player's lap counting
  armed, gas held. The ROM's own lap and finish logic ends the race and shows
  its post-race "ENTER YOUR NAME" screen.
- Handing car 0 to the AI driver (kind 1) hangs the game, so that approach was
  not used.

| pair | draws | tris | rects | tex | MAE | PSNR | edge r | calls from driver | depth-0 LOD agree (child) | py walker calls |
|---|---|---|---|---|---|---|---|---|---|---|
| menu_after_start | 98 | 767 | 79 | 46 | 4.59 | 25.4 | 0.945 | 13/13 | 13 (0) | 13 ✓ |
| menu_tracksel | 108 | 2739 | 85 | 58 | 6.10 | 24.3 | 0.928 | 17/17 | 17 (0) | 17 ✓ |
| race_t1_a | 122 | 366 | 73 | 64 | 4.74 | 25.9 | 0.885 | 103/103 | 98 (5) | 143 ✓ |
| race_t2_a | 306 | 1188 | 73 | 179 | 4.96 | 24.9 | 0.896 | 133/133 | 128 (5) | 200 ✓ |
| boot_8s | 409 | 2157 | 10 | 453 | 4.22 | 27.6 | 0.931 | 122/122 | 102 (20) | 161 ✓ |
| **battle_a** (2P split) | 121 | 827 | 17 | 108 | 2.27 | 30.0 | 0.947 | 59/59 | 57 (2) | 70 ✓ |
| **stunt_a** | 123 | 967 | 34 | 137 | 4.84 | 24.8 | 0.867 | 54/54 | 49 (5) | 73 ✓ |
| **pause_a** | 212 | 383 | 139 | 73 | 3.82 | 25.9 | 0.941 | 119/119 | 114 (5) | 149 ✓ |
| **pause_b** (cursor moved) | 212 | 383 | 139 | 73 | 3.87 | 25.9 | 0.942 | 119/119 | 114 (5) | 149 ✓ |
| **results_a** (name entry) | 209 | 812 | 76 | 328 | 4.53 | 25.9 | 0.936 | 61/61 | 51 (10) | 97 ✓ |
| **results_b** | 209 | 812 | 76 | 328 | 4.56 | 25.9 | 0.935 | 61/61 | 51 (10) | 97 ✓ |

**Framebuffer effects:** none in the new screens either. Pause, results and
battle split-screen are plain DLs; battle uses two scissored viewports in one
task.

![phase-2 pairs: emulator | RenderHLE | diff×4 (battle, stunt, pause, results)](065-p2-pairs.png)

### 13.9 Files

| path | phase 2 |
|---|---|
| `gamecore/render/rdl.h` | `RdlObjCall`, `RdlObjMapEntry`, provenance, `clip_x_scale`, host view, pack API |
| `gamecore/render/rdl_interp.c` | object calls and call-edge batching, NoN near plane, widened x clip |
| `gamecore/render/rdl_obj.c` | draw-driver map merge (driver wins over scan) |
| `gamecore/render/rdl_driver.c` | `rdl_driver_track_objmap`, `RdlHostView` |
| `gamecore/render/rdl_hostcull.c` | `rdl_host_scenery_cull` (needs gamecore/track at link) |
| `gamecore/render/rdl_pack.c` | RDLF v1 blob |
| `tools/render/rdl_dump.c` | `--pack --driver --driver-check --scan --aspect --ws-audit --export-glb`, census keys |
| `tools/render/gen_combiners.py` | generator |
| `tools/render/make_test_pack.py` | resources-folder fixture |
| `tools/render/capture.py` | `phase2`, `results` |
| `RenderHLE/RHLEDrawList.swift` | `RHLEFrame` (RDLF parser), `RHLEImage` |
| `RenderHLE/RHLERenderer.swift` | API, pipelines/precompile, encode, GLB draw |
| `RenderHLE/RHLEShaders.swift` | prelude, vertex (+GLB), uber |
| `RenderHLE/RHLECombinersGen.swift` | GENERATED |
| `RenderHLE/RHLETextureCache.swift`, `RHLEModels.swift` | texture cache, GLB |
| `dumps/render/pairs`, `dumps/render/states` | captures the tests use |

Run: `GC_BUILD_DIR=/tmp/render-build gamecore/render/test.sh` (ALL PASS; step 12 first builds the gamecore/ported library into `$GC_BUILD_DIR/ported`).

## 14. Open items (after phase 2)

**App and drivers**

- **App wiring** (app lane + GameCoreBridge): call `rdl_run_frame` +
  `rdl_pack_frame` at the gfx-task shim, `RHLERenderer.encode` in the MTKView
  pass, and `rdl_set_host_view` on resize. This lane did not touch app files.
- **Scan fallback (labelled scaffolding):** ~~streams that no scene node
  references in the frame~~ — explained in sec. 15: `F1FLAGG31` is in the
  *older* gfx task of race_t2_a; the newest task (what the driver just emitted)
  holds `F1FLAGG32` and is identified 100 % at emission. With emission-time
  identity in the running game every task is captured when it is built, so the
  scan is only needed by dump tools looking at the older task.
- ~~Child-node LOD and the DL emission tail~~: the generated 0x8009C8F0 /
  0x8009DD88 ports cover both; the replay reproduces wheel/SHEEN levels
  exactly (sec. 15).
- **Integration:** the production build must route 0x8009EBC0 to
  `rdl_host_scenery_cull_rom` (hand port of the track lane wrapped by the host
  view; today only `rdl_replay` installs it, through `pp_hand_table`), and call
  `rdl_emit_objmap` around the per-view func_8009F058 loop (gfx-task shim).

**Rendering not yet modelled**

- VI anti-alias / divot, dither, noise, detail/sharpen LOD (unused).
- SHEEN texgen detail beyond the standard rule.
- An LLE reference pair (angrylion / parallel-RDP) for a pixel-closer bar.

**Content**

- `aliases.json` from the extractor for animated textures (docs/062 owner); the
  renderer side is done.
- GLB: lights on GLB normals use the call's lights; texgen (SHEEN) on GLB
  substitutes is not applied.

# Phase 2b

## 15. Object identity at emission time (decompiled scene draw driver)

**What draws the scene.** The frame builder Input_ProcessGameplayPad
(0x800A04C4, `gamecore/ported/gen/render`) calls, for each viewport
`i < *(u8 *)0x80146204`:

```
func_8009F058(i, 0x80150B70 + i*152)    gamecore/wave2/loop/gen   PASS 10/10
  ├─ 0x8009EBC0(view, eye+36, 0)        scenery mask (no generated port; hand port gamecore/track trk_scenery_cull)
  ├─ camera, viewport, guPerspective/guLookAtF (host shims, docs/060)
  └─ 0x8009DD88 scene walker            gamecore/ported/gen/track ("track_collision_wall")  PASS 118/118
       └─ 0x8009C8F0 geometry + LOD + DL emission  ("particle_system")           PASS 128/128
```

(The generated files carry the matched-decomp group names; the addresses are
the identity.) So the whole driver, including the child-node LOD and the
emission tail that phase 2 listed as missing, exists as validated C.

**Replay.** `tools/render/rdl_replay.c` (`make -C gamecore/render replay`):

1. copies the dump's RDRAM into the ported runtime's mirror;
2. moves the gfx cursor `0x801497C8` into the pp scratch area (0x80800000), so
   the driver's output cannot overwrite anything it reads;
3. installs one hand-port dispatch entry, 0x8009EBC0 →
   `rdl_host_scenery_cull_rom` (the track lane's `trk_scenery_cull` behind the
   host view), through `pp_hand_table`;
4. runs the per-view `func_8009F058` loop exactly as 0x800A04C4 does;
5. links the **production** ported library: an unported callee would be a loud
   stub. On every capture: **0 stubbed callees**, 118–327 host-shim calls
   (gu*, memcpy).

**Comparison.** For each gfx task in the dump, the interpreter lists every G_DL
into an identified object stream (node tables **and** the independent OBHD
scan, `no_culldl`, i.e. the G_DL list as the CPU wrote it; G_CULLDL is the RSP's
bounding test after emission). The replay's emitted G_DLs into model level
streams must be the identical sequence.

| set | frames | identical | emitted calls |
|---|---|---|---|
| tools/render/pairs + dumps/render/pairs | 11 | **11** | 1,168 |
| dumps/m64-content, m64-stunt, m64ctl (race, stunt, obstacle, battle, menus, car select, track select) | 104 | **104** | — |

- Battle (2 viewports) matches with both `func_8009F058` calls, the scenery mask
  recomputed per view.
- Wheel and SHEEN child-node levels, which the depth-0 LOD select of
  gamecore/track could not reproduce (sec. 13.2), match exactly.
- 0 streams are held by two records (no ambiguity), 0 emitted streams lie
  outside the node tables.
- **Which task matches:** the newest one (the driver re-run on the current
  state reproduces the frame just built). In boot_8s / race_t2_a the other,
  displayed task is one game frame older: boot_8s differs in one wheel LOD
  (L1 vs L0), race_t2_a in the animated flag frame (`F1FLAGG31` vs `F1FLAGG32`).
  That is the whole explanation of the phase-2 "scan fallback".

**Production identity: `rdl_emit_objmap()`** (`gamecore/render/rdl_driver.c`,
no ported-runtime dependency). Input: the emitted DL bytes. Output: one
`RdlObjMapEntry` per distinct G_DL target that is a level stream of a scene
node's record, with provenance `RDL_OBJSRC_EMIT` (3). The replay checks the
whole path: emitted bytes → `rdl_emit_objmap` → `RdlParams.objmap` (no tables,
no scan) → interpreter on the matched task's real DL. Every object call is
identified, with and without G_CULLDL (e.g. race_t2_a 129/129 and 197/197,
battle_a 59/59 and 70/70). The merge rank is emit > driver tables > scan
(`rdl_obj.c`); the RDLF object `source` byte carries it to Swift
(`RHLEObject.source`, `.fromEmission`).

**Widescreen, end to end.** With `--aspect 16:9` the host view's force_all
reaches the ROM call site of 0x8009EBC0 inside the decompiled func_8009F058.
On race_t2_a the driver then emits **217** object calls instead of the frame's
197 (20 scenery calls the 4:3 stretch mask hid). With the default 4:3 view the
hand port reproduces the ROM: the replay is identical to the frame.

**Tests** (`gamecore/render/test.sh` step 12, ALL PASS):

- replay identical on 11/11 pairs, 0 stubbed callees, emission identity covers
  every call (culled and unculled);
- replay identical on 104/104 census dumps;
- 16:9 replay emits more calls than 4:3 (217 > 197), 4:3 == frame.

**Evidence.** The replay adds a behavioural cross-check of the generated
driver ports on 115 frames (V1 evidence for the ports, not a gate change).
The renderer lane stays **V1**.

**Files (phase 2b)**

| path | change |
|---|---|
| `tools/render/rdl_replay.c` | new: replay + comparison + `--json`, `--objmap`, `--aspect`, `--no-hostcull` |
| `gamecore/render/rdl_driver.c` | `rdl_emit_objmap` |
| `gamecore/render/rdl_hostcull.c` | `rdl_host_scenery_cull_rom` (ROM signature, host force_all) |
| `gamecore/render/rdl.h` | `RDL_OBJSRC_EMIT`, the two prototypes |
| `gamecore/render/rdl_obj.c` | provenance rank merge |
| `gamecore/render/Makefile` | `replay` target (builds `gamecore/ported` lib into `$GC_BUILD_DIR/ported`) |
| `RenderHLE/RHLEDrawList.swift` | `RHLEObject.source`, `.fromEmission` |
