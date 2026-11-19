import re,glob,collections
fn={}
for l in open('/tmp/native-integrate/fnlist.tsv'):
    p=l.rstrip('\n').split('\t')
    if len(p)>=3: fn[p[0]]=p[1]
R=__import__('os').path.abspath(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'..','..','..'))+'/'
files=['tools/native/targeted/r2_b4_skips.tsv','tools/native/targeted/u4r2_skips.tsv','tools/native/targeted/u5_skips.tsv','tools/native/targeted/u5r2/skips.tsv','tools/native/targeted/r2u6_skips.tsv','tools/native/evidence/r1-B3-skips.tsv','tools/native/evidence/r1-B5-skipped-cases.tsv','tools/native/evidence/r2-B5-skipped-cases.tsv','tools/native/evidence/r2-B6-skips.tsv','tools/native/targeted/b9_skips.txt','tools/native/targeted/r2_b9_skips.txt']
S=collections.defaultdict(set)
for f in files:
    for l in open(R+f):
        if l.startswith('#'): continue
        name=re.split(r'[\t ]',l.strip())[0]
        for h in re.findall(r'\b[0-9a-f]{16}\b',l): S[name].add(h)
n=0
with open('/tmp/native-integrate/skips.tsv','w') as o:
    for name,hs in sorted(S.items()):
        if name in fn:
            o.write('%s\t%s\n'%(fn[name],','.join(sorted(hs)))); n+=1
print(n,'functions',sum(len(h) for h in S.values()),'hashes')
