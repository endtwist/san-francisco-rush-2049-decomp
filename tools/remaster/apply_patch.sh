#!/bin/sh
# tools/remaster/apply_patch.sh [--check | --revert] — turn the renderer's remaster pack support on or off in your checkout.
#
#   (no option)  check that tools/remaster/renderer.patch applies to the current tree, apply it, print how to build and run
#   --check      only say whether it applies (or is applied already); changes nothing
#   --revert     take it out again (the tree is as it was before)
#
# The patch changes only the hosts and the renderer (Rush2049-Mac/Sources, Rush2049-Win/src, Rush2049-Win/build.sh, Rush2049-Win/tests,
# tools/render), never game/: the game runs the same with or without it, and the renderer draws the same frames without a pack and
# with high quality off. It adds (Mac app, Windows app and the offscreen tool tools/render/rhle_render alike):
#   - RUSH_PACK=<dir> (Mac: or `defaults write Rush2049 Pack <dir>`): <dir>/textures/<KEY>.png and textures/aliases.json are searched
#     before the resources folder; <dir>/models/*.glb replace objects (built over several frames, the game's own geometry drawn
#     meanwhile). On the Mac, replacement PNGs are decoded on a background queue and idle textures are kept 10 minutes;
#   - the car bodies: the host names the object map's records and reads each car body's paint (TLUT entries 32, 64, 96) from the frame
#     (GameCoreBridge/gcb.c, gcb_remaster.c); a repaintable <OBJ>@paint.glb is repainted in the car's colours;
#   - glyph cells: with <dir>/textures/glyph_boxes.json a font glyph is drawn from its cell of the replacement page, at its own size;
#   - high quality: 4x MSAA, 16x anisotropic trilinear filtering, CPU mip chains, alpha-to-coverage cut-outs, the replaced car bodies
#     one level of detail finer, the round wheel (<dir>/models/WHEELWHEEL1_LOD_LOD0.glb, drawn with the game's wheel textures), the
#     rounded N64 car bodies (<dir>/models/body_smoothing.json), per-pixel fog, car paint reflections (a live environment cube), the
#     round sky, and the widescreen race layout (HUD at the screen edges, split-screen views widened; menus stay 4:3).
#     RUSH_HQ=1/0, else (Mac) the user default HighQuality (View > High Quality, Cmd-Shift-H), else on when a pack is loaded; F7 toggles
#     it on Windows. RUSH_REFLECTIONS=0, RUSH_ROUND_SKY=0 turn those two off. Off draws the same frames as without the patch;
#   - background mode for automated runs (RUSH_BACKGROUND=1, on by default with RUSH_SHOT): the window off-screen and never active, no
#     Dock icon, no audio device.
# The pack itself is built by tools/remaster/build_pack.sh from your own ROM and discs.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
PATCH="$HERE/renderer.patch"
cd "$ROOT"
MODE=apply
case "${1:-}" in
  "") ;;
  --check) MODE=check;;
  --revert) MODE=revert;;
  -h|--help) sed -n '2,25p' "$0"; exit 0;;
  *) echo "unknown option $1 (--help)"; exit 2;;
esac

# the patch may touch only the hosts and the renderer
bad=$(sed -n 's|^diff --git a/\([^ ]*\) .*|\1|p' "$PATCH" | grep -v -E '^(Rush2049-Mac/Sources/|Rush2049-Win/src/|Rush2049-Win/tests/|Rush2049-Win/build\.sh$|tools/render/)' || true)
[ -z "$bad" ] || { echo "error: renderer.patch touches files outside the hosts and the renderer:"; echo "$bad"; exit 1; }

if git apply --check "$PATCH" 2>/dev/null; then state=unapplied
elif git apply --reverse --check "$PATCH" 2>/dev/null; then state=applied
else state=conflict; fi

case "$MODE.$state" in
  *.conflict)
    echo "renderer.patch neither applies to nor is applied in this tree (local changes in the files it touches?):"
    git apply --check "$PATCH" || true
    exit 1;;
  check.unapplied) echo "renderer.patch applies cleanly (not applied)."; exit 0;;
  check.applied) echo "renderer.patch is applied (--revert takes it out)."; exit 0;;
  revert.unapplied) echo "renderer.patch is not applied; nothing to revert."; exit 0;;
  revert.applied)
    git apply --reverse "$PATCH"
    echo "renderer.patch reverted. Rebuild: Rush2049-Mac/build.sh"
    exit 0;;
  apply.applied) echo "renderer.patch is applied already.";;
  apply.unapplied)
    git apply "$PATCH"
    echo "renderer.patch applied:"
    git apply --stat "$PATCH";;
esac
PACK="$HOME/Library/Application Support/Rush2049/Pack"
cat <<EOF

Build:  Rush2049-Mac/build.sh            (release: Rush2049-Mac/build.sh release)
Run:    RUSH_PACK="$PACK" Rush2049-Mac/.build/debug/Rush2049
        (or once: defaults write Rush2049 Pack "$PACK"; RUSH_PACK=0 turns it off for a run)
Undo:   tools/remaster/apply_patch.sh --revert
EOF
