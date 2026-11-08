#!/usr/bin/env python3
"""Parse a mupen64plus .mpk (4 x 32 KiB controller paks) per the libultra PFS layout:
page0 id, page1 inode table, page2 inode backup, pages3-4 directory (16 x 32-byte __OSDir), data from page 5.
usage: mpk_parse.py file.mpk [pak#] [--dump-dir DIR]"""
import sys, struct, os
def parse(pak):
    inode=[struct.unpack('>H',pak[0x100+i*2:0x102+i*2])[0] for i in range(128)]
    files=[]
    for i in range(16):
        e=pak[0x300+i*32:0x320+i*32]
        gc,cc,sp,st,rs,ds=struct.unpack('>IHHBBH',e[:12])
        ext=e[12:16]; name=e[16:32]
        if gc==0 and cc==0: continue
        pages=[]; p=sp
        while p not in (1,3) and len(pages)<128 and p>=5:
            pages.append(p); p=inode[p]
        data=b''.join(pak[q*256:(q+1)*256] for q in pages)
        files.append(dict(slot=i,game_code=gc,company=cc,start=sp,status=st,data_sum=ds,ext=ext,name=name,pages=pages,data=data))
    return inode,files
if __name__=='__main__':
    d=open(sys.argv[1],'rb').read()
    paks=[int(sys.argv[2])] if len(sys.argv)>2 and sys.argv[2].isdigit() else range(len(d)//0x8000)
    dd=sys.argv[sys.argv.index('--dump-dir')+1] if '--dump-dir' in sys.argv else None
    for p in paks:
        inode,files=parse(d[p*0x8000:(p+1)*0x8000])
        print(f'pak {p}: {len(files)} files, free pages {sum(1 for x in inode[5:] if x==3)}')
        for f in files:
            print(f"  slot {f['slot']}: game_code {f['game_code']:08X} ({f['game_code'].to_bytes(4,'big')}) company {f['company']:04X} ({f['company'].to_bytes(2,'big')}) start {f['start']} status {f['status']} sum {f['data_sum']:04X} ext {f['ext'].hex()} name {f['name'].hex()} pages {f['pages']} size {len(f['data'])}")
            if dd:
                os.makedirs(dd,exist_ok=True)
                open(f"{dd}/pak{p}_slot{f['slot']}.bin",'wb').write(f['data'])
