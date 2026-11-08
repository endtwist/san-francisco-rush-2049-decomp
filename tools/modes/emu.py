#!/usr/bin/env python3
"""Tiny controller for the private headless emulator in /tmp/m64-modes (copy of /tmp/m64ctl harness).
usage: emu.py start | press <hex> [sec] | hold <hex> | shot <name> | dump <path> | save <path> | load <path> | quit | frame"""
import sys, os, time, subprocess, struct, zlib
D='/tmp/m64-modes'
ROM='/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64'
def cmd(s):
    open(D+'/cmd.tmp','w').write(s+'\n'); os.rename(D+'/cmd.tmp',D+'/cmd')
    t=time.time()
    while os.path.exists(D+'/cmd') and time.time()-t<10: time.sleep(0.05)
def btn(v): open(D+'/buttons.txt','w').write('0 0x%08x\n'%v)
def png(raw,w,h,path):
    rows=[]
    stride=len(raw)//h
    for y in range(h-1,-1,-1):
        rows.append(b'\0'+raw[y*w*3:(y+1)*w*3])
    def ch(t,d): c=struct.pack('>I',len(d))+t+d; return c+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+ch(b'IDAT',zlib.compress(b''.join(rows)))+ch(b'IEND',b''))
a=sys.argv[1]
if a=='start':
    btn(0)
    for f in ('cmd',): 
        try: os.unlink(D+'/'+f)
        except FileNotFoundError: pass
    subprocess.Popen([D+'/m64play',ROM,D],stdout=open(D+'/run.log','w'),stderr=subprocess.STDOUT,env=dict(os.environ,SDL_AUDIODRIVER='dummy'))
elif a=='press':
    btn(int(sys.argv[2],0)); time.sleep(float(sys.argv[3]) if len(sys.argv)>3 else 0.15); btn(0); time.sleep(0.4)
elif a=='hold': btn(int(sys.argv[2],0))
elif a=='shot':
    p=D+'/shot.raw'; cmd('shot '+p); time.sleep(0.3)
    raw=open(p,'rb').read()
    w=int(os.environ.get('W','640')); h=int(os.environ.get('H','480'))
    png(raw,w,h,D+'/'+sys.argv[2]+'.png'); print(D+'/'+sys.argv[2]+'.png')
elif a in('dump','save','load'): cmd(a+' '+sys.argv[2]); time.sleep(0.5)
elif a=='quit': cmd('quit')
elif a=='frame': print(open(D+'/play/frameinfo').read().strip(), open(D+'/play/state').read().strip() if os.path.exists(D+'/play/state') else '')
