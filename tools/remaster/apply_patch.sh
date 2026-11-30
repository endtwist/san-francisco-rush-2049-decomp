#!/bin/sh
# tools/remaster/apply_patch.sh [--check | --revert] — turn the renderer's remaster pack support on or off in your checkout.
#
#   (no option)  check that tools/remaster/renderer.patch applies to the current tree, apply it, print how to build and run
#   --check      only say whether it applies (or is applied already); changes nothing
#   --revert     take it out again (the tree is as it was before)
#
# The patch changes only the hosts and the renderer (Rush2049-Mac/Sources, Rush2049-Win/src, tools/render), never game/: the game runs
# the same with or without it. It adds:
#   - RUSH_PACK=<dir> (Mac: or `defaults write Rush2049 Pack <dir>`): <dir>/textures/<KEY>.png and textures/aliases.json are searched
#     before the resources folder (Mac and Windows), <dir>/models/*.glb replace objects (Mac);
#   - the pack's and the resources folder's PNGs decoded on a background queue, idle textures kept 10 minutes, one command buffer for a
#     refresh's mipmaps (no stalls as track sections come back into view);
#   - the car bodies: the host names the object map's records and reads each car body's paint (TLUT entries 32, 64, 96) from the frame
#     (GameCoreBridge/gcb.c, gcb_remaster.c); RHLEModels repaints a repaintable <OBJ>@paint.glb in the car's colours on a background queue;
#   - high quality (Mac; its own set of hunks, after the pack's): 4x MSAA, 16x anisotropic trilinear filtering, CPU mip chains, alpha-to-
#     coverage cut-outs, the replaced car bodies one level of detail finer. RUSH_HQ=1/0, else the user default HighQuality (View > High
#     Quality, Cmd-Shift-H), else on when a pack is loaded. Off draws the same frames as without the patch.
# The pack itself is built by tools/remaster/build_pack.sh from your own discs.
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
  -h|--help) sed -n '2,19p' "$0"; exit 0;;
  *) echo "unknown option $1 (--help)"; exit 2;;
esac

# the patch may touch only the hosts and the renderer
bad=$(sed -n 's|^diff --git a/\([^ ]*\) .*|\1|p' "$PATCH" | grep -v -E '^(Rush2049-Mac/Sources|Rush2049-Win/src|tools/render)/' || true)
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
