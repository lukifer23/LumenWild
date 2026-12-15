#pragma once
// Bake all edge combinations at palette time. Each corner is a pair
// of concentric quarter circles meeting the adjacent straight rails.
// The padded display grid lets a worker test a join at the map edge.
static D railTops[3][16][64];
static D rail_texel(int block,int ways,int x,int z,int grain) {
  int a=min(x,7-x),b=min(z,7-z);
  if(!ways || ways==1 || ways==4) ways=5;
  if(ways==2 || ways==8) ways=10;
  bool vert=ways&5,hor=ways&10,corner=vert && hor && (ways&5)!=5 && (ways&10)!=10;
  bool beam=(vert && (z&3)==1) || (hor && (x&3)==1);
  bool metal=false;
  if(corner) {
    int u=(ways&2) ? 7-x : x,v=(ways&4) ? 7-z : z;
    int d=(2*u+1)*(2*u+1)+(2*v+1)*(2*v+1);
    metal=(d>=4 && d<16) || (d>=144 && d<196);
    beam=(u==v || !u || !v);
  } else {
    bool alongZ=(z<6 && (ways&1)) || (z>=2 && (ways&4));
    bool alongX=(x<6 && (ways&8)) || (x>=2 && (ways&2));
    metal=(a==1 && alongZ) || (b==1 && alongX);
  }
  if (metal) {
    if(block==SUN_RAIL) return beam ? 0xffffdd : 0x76fff1;
    if(block==BELL_STOP) return beam ? WHITE : 0xffb239;
    return beam ? WHITE : 0xd8c598;
  }
  if(block==BELL_STOP && a>=2 && b>=2) return a+b>=5 ? 0xffdf74 : 0xaf392e;
  if(block==SUN_RAIL && a+b>=4 && (a==3 || b==3)) return 0x198995;
  if(beam) return grain>53 ? 0xc5854a : 0x995236;
  return grain>42 ? 0x422936 : 0x332735;
}
static void rail_textures(void) {
  for(int a=RAIL;a<=BELL_STOP;a++) for(int i=0;i<16;i++)
    for(int k=0;k<64;k++)
      railTops[a-RAIL][i][k]=rail_texel(a,i,k%8,k/8,hash(k+a*13)%89);
}
