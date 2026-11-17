#!/usr/bin/env python3
"""make_resources.py RESDIR — kept for the scripts that call it (tools/playable/run,
tools/gate/*.sh): writes the game-data part of the single resources folder with the
references/rom-and-resources.md extractor tools/standalone/extract.py (v2 manifest, named resource files,
code-image DATA sections only; no code, no boot.bin, no code_XXXXXX.bin).
usage: python3 tools/playable/make_resources.py RESDIR   (ROM: $GC_ROM or the repo's .z64)
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'standalone'))
import extract  # noqa: E402

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    sys.exit(extract.main(['extract.py', sys.argv[1]]))
