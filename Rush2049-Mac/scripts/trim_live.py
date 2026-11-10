# Rush2049-Mac/scripts/trim_live.py IN.wav OUT.wav — first 40 s of a RUSH_AUDIO_REC
# recording from its first non-silent frame; reports zero runs (device gaps).
import wave, numpy as np, sys
w=wave.open(sys.argv[1]); sr=w.getframerate(); x=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').reshape(-1,2)
z=(np.abs(x).sum(1)==0).astype(np.int8); d=np.diff(np.concatenate([[0],z,[0]])); st=np.nonzero(d==1)[0]; en=np.nonzero(d==-1)[0]
runs=[(int(s),int(e-s)) for s,e in zip(st,en) if e-s>=64]
print('rate',sr,'zero runs >=64 frames:',len(runs),runs[:8])
first=np.nonzero(z==0)[0][0]
y=x[first:first+int(40*sr)]
o=wave.open(sys.argv[2],'wb'); o.setnchannels(2); o.setsampwidth(2); o.setframerate(sr); o.writeframes(y.tobytes()); o.close()
print('leading silence (priming)',first,'frames = %.1f ms'%(first*1000/sr))
