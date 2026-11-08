import sys
p = sys.argv[1]; s = open(p).read()
if 'census_pilog' not in s:
    s = s.replace('static void dma_pi_write(struct pi_controller* pi)\n{', '''#include <stdio.h>
#include <stdlib.h>
static FILE* census_pilog(void){ static FILE* f; static int init; if(!init){ init=1; const char* p=getenv("M64_PILOG"); if(p){ f=fopen(p,"a"); if(f) setvbuf(f,NULL,_IOLBF,0);} } return f; }
static void dma_pi_write(struct pi_controller* pi)
{''', 1)
    s = s.replace('    unsigned int cycles = handler->dma_write(opaque, dram, dram_addr, cart_addr, length);', '''    { FILE* lf = census_pilog(); if (lf) fprintf(lf, "D %08X %06X %X\\n", cart_addr, dram_addr, length); }
    unsigned int cycles = handler->dma_write(opaque, dram, dram_addr, cart_addr, length);''', 1)
    open(p, 'w').write(s)
