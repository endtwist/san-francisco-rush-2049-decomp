"""Where the content tests and exporters find their captured inputs.

Everything a test depends on is archived under dumps/ (docs/056 sec. 9: tests
prefer the durable archive). The /tmp emulator session dirs are used only as a
fallback when the archive is absent (e.g. a fresh capture not yet archived).

  dumps/m64-content/          RDRAM dumps: cars, tracks 2/3/5/6, battles
  dumps/m64-stunt/            RDRAM dumps: stunt1-4, obstacle1 (<name>_t08.bin)
  dumps/m64ctl/               RDRAM dumps: track1, track4
  dumps/content/drive/        RDRAM dumps + screenshots of driven races (capture.py drive), observations only
  dumps/content/rice/user/    Rice texture dumps (copy of the user's Mupen64plus texture_dump/Rush 2049)
  dumps/content/rice/content/ Rice dumps of the content capture sessions (/tmp/m64-content/home/...)
  dumps/content/rice/stunt/<session>/  Rice dumps of the stunt sessions (/tmp/m64-stunt/rice)
  dumps/content/shots/content/ emulator screenshots, content captures (/tmp/m64-content/shots)
  dumps/content/shots/stunt/   emulator screenshots, stunt captures (/tmp/m64-stunt/shots)
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
ARCH = os.path.join(ROOT, 'dumps', 'content')


def _pick(archived, fallback):
    return archived if os.path.isdir(archived) else fallback


D = os.path.join(ROOT, 'dumps', 'm64-content')
SD = os.path.join(ROOT, 'dumps', 'm64-stunt')
CTL = os.path.join(ROOT, 'dumps', 'm64ctl')
DRIVE = os.path.join(ARCH, 'drive')   # driven-race dumps (capture.py drive): render-state / prop observations
RICE_USER = _pick(os.path.join(ARCH, 'rice', 'user'),
                  os.path.expanduser('~/Library/Application Support/Mupen64plus/texture_dump/Rush 2049'))
RICE_CONTENT = _pick(os.path.join(ARCH, 'rice', 'content'),
                     '/tmp/m64-content/home/Library/Application Support/Mupen64Plus/texture_dump/Rush 2049')
RICE_STUNT = _pick(os.path.join(ARCH, 'rice', 'stunt'), '/tmp/m64-stunt/rice')
SHOTS = _pick(os.path.join(ARCH, 'shots', 'content'), '/tmp/m64-content/shots')
SSHOTS = _pick(os.path.join(ARCH, 'shots', 'stunt'), '/tmp/m64-stunt/shots')

# The app's single resources folder (docs/056 sec. 9; Rush2049-Mac/Resources/README.md):
#   textures/<KEY>.png (docs/062 key; shared by every venue/car that uses the image).
# The extracted whole-venue / car meshes are content-tool data, not app resources (the app does not read them,
# docs/084; moved out of Rush2049-Mac/Resources by the batch 12 integration, docs/056 sec. 9 "App cleanup"):
#   tools/content/meshes/<name>_mesh.json, <name>_textures.json (entry 'png': 'textures/<KEY>.png', relative
#   to RES_ROOT), <name>_aliases.json
RES_ROOT = os.path.join(ROOT, 'Rush2049-Mac', 'Resources')
MESHES = os.path.join(ROOT, 'tools', 'content', 'meshes')
TEXTURES = os.path.join(RES_ROOT, 'textures')


def mesh_path(name):
    return os.path.join(MESHES, name + '_mesh.json')


def manifest_path(name):
    return os.path.join(MESHES, name + '_textures.json')


def tex_png(key):
    return os.path.join(TEXTURES, key + '.png')


def read_png(path):
    """-> (w, h, RGBA bytes); PIL when present, else the stdlib decoder."""
    try:
        from PIL import Image
        im = Image.open(path).convert('RGBA')
        return im.width, im.height, im.tobytes()
    except ImportError:
        import rice_compare
        return rice_compare.read_png_rgba(path)


def entry_rgba(e, texdir=None):
    """RGBA bytes of a manifest entry: resources PNG ('png') or a staged .rgba ('file')."""
    if 'png' in e:
        p = os.path.join(RES_ROOT, e['png'])
        return read_png(p)[2] if os.path.exists(p) else None
    p = os.path.join(texdir or '', e['file'])
    return open(p, 'rb').read() if os.path.exists(p) else None
