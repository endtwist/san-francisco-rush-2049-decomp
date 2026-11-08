#!/usr/bin/env python3
"""Interactive mupen64plus debugger driver (private harness /tmp/m64-modes).
Loads a savestate, holds buttons, then arms EXEC breakpoint A; when it fires dumps
memory ranges, arms breakpoint B, and on B dumps again.
usage: dbg_capture.py <state> <buttons> <delay> <bpA> <bpB> <outprefix> addr:len [addr:len...]"""
import subprocess, sys, time, os, threading, queue, re
st,btn,dly,bpa,bpb,out=sys.argv[1:7]; ranges=[r.split(':') for r in sys.argv[7:]]
ROM='/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64'
open('/tmp/m64-modes/buttons.txt','w').write('0 0x00000000\n')
import pty
mfd,sfd=pty.openpty()
p=subprocess.Popen(['/opt/homebrew/bin/mupen64plus','--corelib','/tmp/m64core-dbg/projects/unix/libmupen64plus.dylib',
  '--configdir','/tmp/m64-modes/cfgdbg','--datadir','/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus',
  '--plugindir','/opt/homebrew/lib/mupen64plus','--debug',ROM],stdin=subprocess.PIPE,stdout=sfd,stderr=sfd,
  env=dict(os.environ,SDL_AUDIODRIVER='dummy'),text=True,bufsize=1)
os.close(sfd)
q=queue.Queue(); log=open(out+'.log','w')
def rd():
    buf=b''
    while True:
        try: d=os.read(mfd,65536)
        except OSError: break
        if not d: break
        buf+=d
        while b'\n' in buf:
            l,buf=buf.split(b'\n',1); l=l.decode('latin1')+'\n'; log.write(l); log.flush(); q.put(l)
threading.Thread(target=rd,daemon=True).start()
def send(s): p.stdin.write(s+'\n'); p.stdin.flush()
def drain():
    out=[]
    while True:
        try: out.append(q.get(timeout=0.8))
        except queue.Empty: return out
def memdump(a,n,path):
    a=int(a,16); n=int(n,0); rows=(n+31)//32
    drain(); send('mem /%dx8w 0x%08x'%(rows,a))
    words=[]
    for l in drain():
        l=l.replace('(dbg)','').strip()
        toks=l.split()
        if toks and all(re.fullmatch('[0-9a-fA-F]{8}',t) for t in toks): words+=toks
    data=b''.join(bytes.fromhex(w) for w in words)[:n]
    open(path,'wb').write(data); print('mem',hex(a),len(data),'->',path)
def wait_for(pat,timeout):
    t=time.time()
    while time.time()-t<timeout:
        try: l=q.get(timeout=0.5)
        except queue.Empty: continue
        if re.search(pat,l): return l
    return None
time.sleep(2); send('run'); time.sleep(6)
open('/tmp/m64-modes/cmd','w').write('load %s\n'%st); time.sleep(2)
open('/tmp/m64-modes/buttons.txt','w').write('0 %s\n'%btn); time.sleep(float(dly))
send('bp add %s 0 8'%bpa)
hit=wait_for(r'(?i)PC at 0x0*%x\b'%int(bpa,16),300); print('A:',hit and hit.strip())
if hit:
    send('regs'); time.sleep(0.5); drain()
    for a,n in ranges: memdump(a,n,'%s_A_%s.bin'%(out,a))
    time.sleep(1); send('bp rm 0'); send('bp add %s 0 8'%bpb); send('run')
    hit=wait_for(r'(?i)PC at 0x0*%x\b'%int(bpb,16),60); print('B:',hit and hit.strip())
    if hit:
        send('regs'); time.sleep(0.5); drain()
        for a,n in ranges: memdump(a,n,'%s_B_%s.bin'%(out,a))
        time.sleep(1)
send('quit'); time.sleep(2); p.kill()
