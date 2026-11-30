#!/bin/sh
# ./extract.sh [path/to/rom]  -- extracts the game data from your own San Francisco Rush 2049 (USA)
# cartridge image into Rush2049-Mac/Resources (read by the Mac and Windows apps and the tests).
# Without an argument it looks for a .z64, .n64 or .v64 in this folder, then in ~/Downloads.
# Options are passed to tools/extract/extract_rom.py (--out DIR, --quiet).
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$(command -v python3 || command -v python) || { echo "extract: Python 3 is needed (https://www.python.org)" >&2; exit 1; }
exec "$PY" "$HERE/tools/extract/extract_rom.py" "$@"
