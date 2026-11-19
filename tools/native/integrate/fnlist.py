import re,subprocess,os
INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?')
ch=subprocess.check_output(['git','diff','--name-only','native/core','HEAD','--','game'],text=True).split()
out=[]
for f in ch:
    if not f.endswith('.c') or f.startswith('game/native/') or not os.path.exists(f): continue
    s=open(f,errors='replace').read()
    for m in INFO.finditer(s): out.append((m.group(2),m.group(3),f))
print(len(out))
open('/tmp/native-integrate/fnlist.tsv','w').write('\n'.join('\t'.join(x) for x in out)+'\n')
