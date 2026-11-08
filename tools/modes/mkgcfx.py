#!/usr/bin/env python3
"""Write a GCFX fixture (core.h format) from a de-swapped RDRAM dump.
usage: mkgcfx.py <rdram_true.bin> <out.gcfx> addr:len [addr:len...]"""
import sys,struct
img=open(sys.argv[1],'rb').read(); sl=[(int(a,16),int(n,0)) for a,n in (x.split(':') for x in sys.argv[3:])]
o=b'GCFX'+struct.pack('>II',1,len(sl))
for a,n in sl: o+=struct.pack('>II',a,n)+img[(a&0x1fffffff):(a&0x1fffffff)+n]
open(sys.argv[2],'wb').write(o+struct.pack('>I',0x454E4421)); print(sys.argv[2],len(o)+4)
