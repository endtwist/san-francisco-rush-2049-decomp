"""Seeds for snd_cmd_post_music_stop (0x800C87F4): the seeds of r2_B6_snd_cmd_post.py with this function's template."""
import importlib.util
import os

_p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'r2_B6_snd_cmd_post.py')
_s = importlib.util.spec_from_file_location('r2_B6_snd_cmd_post', _p)
_m = importlib.util.module_from_spec(_s)
_s.loader.exec_module(_m)
TEMPLATE = _m.TEMPLATE_MUSIC_STOP
seeds = _m.seeds
