import os
import shutil
import subprocess
import sys
W = '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50'
sys.path.insert(0, W + '/tools/refactor')
import gobj
tmp = '/tmp/native-r3-U5/gramhead'
shutil.rmtree(tmp, ignore_errors=True)
os.makedirs(tmp)
copy = os.path.join(tmp, 'game')
shutil.copytree('/tmp/native-r3-U5/ref/game', copy, symlinks=True)
shutil.rmtree(os.path.join(copy, 'native'), ignore_errors=True)
shutil.copytree(W + '/game/native', os.path.join(copy, 'native'), symlinks=True)
troot = gobj.shadow_root(os.path.join(tmp, 'root'), 'game', copy)
print('head root', troot, flush=True)
bcopy = os.path.join(tmp, 'basegame')
shutil.copytree('/tmp/native-r3-U5/ref/game', bcopy, symlinks=True)
broot = gobj.shadow_root(os.path.join(tmp, 'rootbase'), 'gamebase', bcopy)
print('base root', broot, flush=True)
env = dict(os.environ, GC_BUILD_DIR='/tmp/native-r3-U5/gram-build')
r = subprocess.run([sys.executable, W + '/tools/refactor/gram.py', '--native-head', '--base', broot, '--head', troot, '--work', '/tmp/native-r3-U5/gram-work', '-j', '2'], env=env, cwd=W)
sys.exit(r.returncode)
