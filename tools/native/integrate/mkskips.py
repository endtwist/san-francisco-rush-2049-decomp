import re,glob,collections
fn={}
for l in open('/tmp/native-integrate/fnlist.tsv'):
    p=l.rstrip('\n').split('\t')
    if len(p)>=3: fn[p[0]]=p[1]
R=__import__('os').path.abspath(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'..','..','..'))+'/'
import glob
files=[f for f in sorted(glob.glob(R+'tools/native/targeted/*skips*')+glob.glob(R+'tools/native/targeted/*/skips*')+glob.glob(R+'tools/native/evidence/*skip*')) ]
files=[f[len(R):] for f in files]
S=collections.defaultdict(set)
for f in files:
    for l in open(R+f):
        if l.startswith('#'): continue
        toks=re.split(r'[\t ]',l.strip()); name=next((t for t in toks[:3] if t in fn),toks[0])   # the function is the first column, or the second where the hash comes first (r3-U1-skips.tsv)
        for h in re.findall(r'\b[0-9a-f]{16}\b',l): S[name].add(h)
n=0
with open('/tmp/native-integrate/skips.tsv','w') as o:
    for name,hs in sorted(S.items()):
        if name in fn:
            o.write('%s\t%s\n'%(fn[name],','.join(sorted(hs)))); n+=1
print(n,'functions',sum(len(h) for h in S.values()),'hashes')
