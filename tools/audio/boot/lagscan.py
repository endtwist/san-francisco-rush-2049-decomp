"""tools/audio/boot/lagscan.py A.wav B.wav START_A START_B — envelope lag of B against A per 2 s window
(5 ms log-RMS envelopes, best lag within +-300 ms): a growing lag = a tempo difference (docs/063 sec. 14)."""
import numpy as np, wave, sys
def load(p):
    w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype(float)/32768; return x.reshape(-1,2).mean(1), w.getframerate()
def env(x,sr,hop=0.005):
    h=int(round(sr*hop)); n=len(x)//h; return np.log(np.sqrt((x[:n*h].reshape(n,h)**2).mean(1)+1e-9))
a,sa=load(sys.argv[1]); b,sb=load(sys.argv[2]); oa=float(sys.argv[3]); ob=float(sys.argv[4])
ea=env(a[int(oa*sa):],sa); eb=env(b[int(ob*sb):],sb)
W=400
for s in range(0,min(len(ea),len(eb))-W-100,W):
    best=(-2,0)
    for L in range(-60,61):
        if s+L<0: continue
        x=ea[s:s+W]; y=eb[s+L:s+L+W]
        if len(y)<W: continue
        c=np.corrcoef(x,y)[0,1]
        if c>best[0]: best=(c,L)
    print('t=%5.1f s  lag %+4d ms  r %.3f'%(s*0.005,best[1]*5,best[0]))
