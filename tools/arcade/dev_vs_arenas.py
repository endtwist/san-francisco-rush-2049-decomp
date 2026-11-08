#!/usr/bin/env python3
"""SE TRACKS/DEV/TRACK1-6 worlds.rom instance clouds vs N64 stunt/battle/obstacle geometry
(8 orientations + translation, see match_n64.best_fit); writes se_dev_vs_n64_arenas.png."""
import sys, os, tempfile, statistics
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
import fsys, match_n64 as M
from worlds_plot import read_worlds
from PIL import Image, ImageDraw
LV=['stunt1','stunt2','stunt3','stunt4','obstacle1']+['battle%d'%i for i in range(1,9)]
Rs={l:M.raster(l) for l in LV}
fs=fsys.Fsys(os.path.join(M.ROOT,'sf2049-chd','sf2049se.chd'))
tmp=tempfile.mkdtemp(); f=os.path.join(tmp,'w')
rows=[]
for slot in range(1,7):
    fid,h=fs.lookup('/TRACKS/DEV/TRACK%d/worlds.rom'%slot); fs.extract(h,f)
    P=np.array([(p[0],-p[2]) for p in read_worlds(open(f,'rb').read())])
    span=P.max(0)-P.min(0)
    res=[]
    for l in LV:
        R=Rs[l]; rs=(R['hi']-R['lo']-400)
        s,k,q=M.best_fit(P,R)
        if q is None: continue
        # bbox similarity using oriented span
        os_=q.max(0)-q.min(0)
        sim=float(np.min(np.minimum(os_,rs)/np.maximum(os_,rs)))
        res.append((s*sim,s,sim,l,q))
    res.sort(key=lambda r:-r[0])
    print('DEV/TRACK%d span %.0fx%.0f'%(slot,*span),' '.join('%s %.2f(on %.2f,bbox %.2f)'%(r[3],r[0],r[1],r[2]) for r in res[:4]))
    rows.append((slot,P,res[:3]))
T=300
img=Image.new('RGB',(T*4,T*len(rows)),'white'); dr=ImageDraw.Draw(img)
for r,(slot,P,top) in enumerate(rows):
    # raw cloud
    xs,ys=P[:,0],P[:,1]; s=(T-30)/max(np.ptp(xs),np.ptp(ys))
    for x,y in P:
        X=10+(x-xs.min())*s; Y=r*T+20+(ys.max()-y)*s; dr.ellipse([X-2,Y-2,X+2,Y+2],fill=(30,30,200))
    dr.text((4,r*T+2),'SE DEV/TRACK%d worlds (%.0fx%.0f ft)'%(slot,np.ptp(xs),np.ptp(ys)),fill=(0,0,0))
    for c,(sc,on,sim,l,q) in enumerate(top):
        R=Rs[l]; base=R['img'].convert('RGB').point(lambda v:225 if v==0 else 140); d2=ImageDraw.Draw(base)
        for x,y in q:
            X=(x-R['lo'][0])/M.CELL; Y=(R['hi'][1]-y)/M.CELL; d2.ellipse([X-3,Y-3,X+3,Y+3],fill=(220,0,0))
        base.thumbnail((T-6,T-24)); img.paste(base,((c+1)*T+3,r*T+20))
        dr.text(((c+1)*T+3,r*T+2),'vs N64 %s on=%.2f bbox=%.2f'%(l,on,sim),fill=(0,0,0))
img.save(os.path.join(HERE,'se_dev_vs_n64_arenas.png'))
