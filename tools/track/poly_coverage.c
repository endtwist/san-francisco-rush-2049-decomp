#include "track_collision.h"
#include <stdio.h>
/* coverage probe: wrap trk_edge_near via macro trick is impossible; re-run
 * poly tests over each decoded list and count outcomes */
int main(int argc,char**argv){
  long ret1=0,retm1=0,ret0=0;
  for(int a=1;a<argc;a++){ u8*A=trk_load_rdram(argv[a],1); trk_mem_attach(A);
   for(int c=1;c<6;c++){ u32 car=0x8014A250+c*0x808;
    for(int w=0;w<4;w++){ f32 pt[3]; for(int k=0;k<3;k++) pt[k]=trk_rf(car+0x244+12*w+4*k);
      s16 q; u32 cell=trk_grid_find(trk_r32(car+0x3A0+4*w),(s16)(s32)pt[0],(s16)(s32)pt[2],&q); if(!cell) continue;
      u32 off=trk_r16(cell+0xC+q*2); if(trk_r8(cell+3)&(0x10<<q)) off|=0x10000; if(!off) continue;
      u32 lst=trk_r32(TRK_G_POLYLISTS)+off; int n=trk_r8(lst); u16 L[256]; trk_polylist_decode(lst+1,n,L,0xffff);
      for(int j=0;j<n;j++){ u32 poly=trk_r32(TRK_G_POLYS)+L[j]*24; f32 best=250,lm[9],lo[3]; u16 sg;
        s32 r=trk_poly_test(poly,&sg,lm,lo,pt,0,&best,-5.0f); if(r==1)ret1++; else if(r==-1)retm1++; else ret0++; }}}}
  printf("poly tests: inside %ld, on-edge(-1) %ld, rejected %ld\n",ret1,retm1,ret0);
}
