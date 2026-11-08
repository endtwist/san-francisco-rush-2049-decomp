#!/usr/bin/env python3
"""De-swap a mupen64plus RDRAM dump (reverse each 4-byte word). usage: deswap.py in out"""
import sys,array
a=array.array('I',open(sys.argv[1],'rb').read()); a.byteswap(); open(sys.argv[2],'wb').write(a.tobytes())
