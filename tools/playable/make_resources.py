#!/usr/bin/env python3
"""make_resources.py RESDIR — kept for the scripts that call it (tools/playable/run,
tools/gate/*.sh): writes a resources folder from your ROM with the extractor of ./extract.sh
(tools/extract/extract_rom.py: data/ by tools/standalone/extract.py, and ui/).
usage: python3 tools/playable/make_resources.py RESDIR
       (ROM: $GC_ROM, else a .z64 / .n64 / .v64 in the repository root or ~/Downloads)
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'extract'))
import extract_rom  # noqa: E402

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    sys.exit(extract_rom.main(['extract_rom.py', '--out', sys.argv[1], '--no-assets']))
