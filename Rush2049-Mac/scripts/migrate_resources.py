#!/usr/bin/env python3
"""Rush2049-Mac/scripts/migrate_resources.py — one-shot move of the app's
assets from the SwiftPM bundle (Sources/Resources, flattened by .process)
into the single resources folder (docs/056 sec. 9, docs/061 sec. 1):

  Rush2049-Mac/Resources/
    textures/<KEY>.png        every extracted venue/car texture, docs/062 key
  tools/content/meshes/<name>_mesh.json   stand-in scene meshes (venue / car), triangles
                              reference textures by key (batch 12: moved out of the app's
                              resources, the app does not read them; docs/056 sec. 9)
  tools/content/meshes/<name>_textures.json  per-mesh texture table (key -> w, h, cms, cmt, ...)
    start/snap_*.gz           start-state RDRAM images (scripts/make_snapshots.sh)
    frontend/                 fe_globals.bin, fe_module_state.bin, rom_strings.json
    ui/                       ROM font sheets + metrics, menu_bg.png
    dev/                      decomp_trajectory.json (self-test reference column)
    models/                   (GLB per OBJS object + LOD; empty)
    data/                     (game data resources by id, data lane; empty)

Legacy-only files (the removed Renderer.loadTrackMesh path: track1.json,
TEX-pointer textures.json + tex_*.rgba/png, car_mesh*.json, car_textures/,
flythrough/ground paths, AI route stand-in) go to Rush2049-Mac/Legacy/, which
the app does not read (deleted in batch 12). Idempotent: skips what is already moved.
"""
import json, os, shutil, struct, sys, zlib

APP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(APP, "Sources", "Resources")
DST = os.path.join(APP, "Resources")
MESHES = os.path.join(os.path.dirname(APP), "tools", "content", "meshes")
LEG = os.path.join(APP, "Legacy", "Resources")


def png(path, w, h, rgba):
    raw = b"".join(b"\0" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def mv(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if os.path.exists(src):
        shutil.move(src, dst)


def main():
    if not os.path.isdir(SRC):
        print("nothing to migrate (Sources/Resources absent)")
        return 0
    os.makedirs(MESHES, exist_ok=True)
    for d in ("textures", "start", "frontend", "ui", "dev", "models", "data"):
        os.makedirs(os.path.join(DST, d), exist_ok=True)
    ntex = ndup = 0
    for name in sorted(os.listdir(SRC)):
        p = os.path.join(SRC, name)
        if name.endswith("_textures") and os.path.isdir(p):
            stem = name[: -len("_textures")]
            man = os.path.join(p, f"{name}.json")
            if os.path.exists(man):
                m = json.load(open(man))
                for key, e in m.items():
                    out = os.path.join(DST, "textures", f"{key}.png")
                    rg = os.path.join(p, e["file"])
                    data = open(rg, "rb").read()
                    if len(data) < e["w"] * e["h"] * 4:
                        sys.exit(f"short rgba {rg}")
                    if os.path.exists(out):
                        ndup += 1
                    else:
                        png(out, e["w"], e["h"], data[: e["w"] * e["h"] * 4])
                        ntex += 1
                    e["png"] = f"textures/{key}.png"
                    e.pop("file", None)
                json.dump(m, open(os.path.join(MESHES, f"{name}.json"), "w"), indent=1, sort_keys=True)
                os.remove(man)
                for e in m.values():
                    pass
            # what is left in the dir is legacy (track1_textures: TEX-pointer set)
            for rest in sorted(os.listdir(p)):
                if rest.startswith(f"{stem}_tex_") and rest.endswith(".rgba"):
                    os.remove(os.path.join(p, rest))          # converted above
                else:
                    mv(os.path.join(p, rest), os.path.join(LEG, name, rest))
            os.rmdir(p)
        elif name.endswith("_mesh.json") and not name.startswith("car_mesh"):
            mv(p, os.path.join(MESHES, name))
        elif name.startswith("snap_"):
            mv(p, os.path.join(DST, "start", name))
        elif name in ("fe_globals.bin", "fe_module_state.bin", "rom_strings.json"):
            mv(p, os.path.join(DST, "frontend", name))
        elif name.startswith("font_") or name == "menu_bg.png":
            mv(p, os.path.join(DST, "ui", name))
        elif name == "decomp_trajectory.json":
            mv(p, os.path.join(DST, "dev", name))
        else:
            mv(p, os.path.join(LEG, name))
    os.rmdir(SRC)
    print(f"textures: {ntex} written, {ndup} shared keys; resources -> {DST}; legacy -> {LEG}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
