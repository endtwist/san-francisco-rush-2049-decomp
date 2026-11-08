# Needs numpy (e.g. /opt/homebrew/bin/python3.14). Reference-only validation:
# finds which ROM-decoded sample best explains the isolated SFX in capB-capA.

import array,sys,numpy as np
sys.path.insert(0,'/Users/joshuagross/Source/rush-2149-rebuild/tools/audio')
import rush_rom,musyx
a=np.array(array.array('h',open('/tmp/m64-audio/emu/capA.raw','rb').read()),dtype=np.float64)
b=np.array(array.array('h',open('/tmp/m64-audio/emu/capB.raw','rb').read()),dtype=np.float64)
n=min(len(a),len(b)); s=int(sys.argv[1])*2 if len(sys.argv)>1 else None
diff=(b[:n]-a[:n]); nz=np.nonzero(diff)[0]; s0=nz[0]
gaps=np.nonzero(np.diff(nz)>4000)[0]; s1=nz[gaps[0]] if len(gaps) else nz[-1]
print('burst frames',s0//2,s1//2)
f0=s0-s0%2; f1=s1-s1%2+2; dl=diff[f0:f1:2]; dr=diff[f0+1:f1:2]
print('diff frames',len(dl), 'L/R rms',dl.std(),dr.std(), 'L/R corr',np.corrcoef(dl,dr)[0,1])
np.save('/tmp/m64-audio/diffL.npy',dl)
r=rush_rom.RushROM(); samp=r.load_file(9); E=musyx.parse_sdir(r.load_file(8))
res=[]
for e in E:
    pcm=np.array(musyx.decode_sample(samp,e),dtype=np.float64)
    if pcm.std()==0: continue
    for semis in np.arange(-24,24.01,0.25):
        ratio=e['rate']/22047.0*2**(semis/12)
        m=int(len(pcm)/ratio)
        if m<len(dl)//4: continue
        x=np.interp(np.arange(min(m,len(dl)+4000))*ratio,np.arange(len(pcm)),pcm)
        # normalized xcorr over lags 0..len(x)-len? use full corr of first len(dl) samples at lag 0..200
        L=min(len(dl),len(x))
        best=0
        for lag in range(0,min(400,len(x)-L+1) if len(x)>L else 1,1):
            xs=x[lag:lag+L]; ds=dl[:L]
            c=np.dot(xs,ds)/(np.linalg.norm(xs)*np.linalg.norm(ds)+1e-9)
            if abs(c)>abs(best): best=c
        res.append((abs(best),best,e['id'],semis,ratio))
res.sort(reverse=True)
for t in res[:10]: print(t)
