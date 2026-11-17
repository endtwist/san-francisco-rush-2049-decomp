#!/usr/bin/env python3
"""Build a resources-folder fixture from a frame directory (rdl_dump --out):
every decoded texture tex/<KEY>.png upscaled xN (nearest) into
OUT/textures/<KEY>.png, plus an aliases.json entry mapping one key to a file
under another name (the many-keys -> one-asset path, references/display-lists-and-textures.md).
A correct renderer samples a replacement in the ORIGINAL texel space, so the
xN pack must render (almost) identically to the decoded textures.

  make_test_pack.py FRAMEDIR OUT [--scale 4] [--recolor KEY]
"""
import json, os, sys
from PIL import Image

src, out = sys.argv[1], sys.argv[2]
scale = int(sys.argv[sys.argv.index('--scale') + 1]) if '--scale' in sys.argv else 4
recolor = sys.argv[sys.argv.index('--recolor') + 1] if '--recolor' in sys.argv else None
os.makedirs(os.path.join(out, 'textures'), exist_ok=True)
keys = sorted(f[:-4] for f in os.listdir(os.path.join(src, 'tex')) if f.endswith('.png'))
aliased = keys[0] if keys else None
for k in keys:
    im = Image.open(os.path.join(src, 'tex', k + '.png')).convert('RGBA')
    im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    if k == recolor:
        r, g, b, a = im.split(); im = Image.merge('RGBA', (b, r, g, a))
    name = ('alias_%s.png' % k) if k == aliased else (k + '.png')
    im.save(os.path.join(out, 'textures', name))
if aliased:
    json.dump({aliased: 'alias_%s.png' % aliased}, open(os.path.join(out, 'textures', 'aliases.json'), 'w'))
print('pack: %d textures x%d -> %s (alias %s)' % (len(keys), scale, out, aliased))
