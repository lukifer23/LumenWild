#pragma once
// Offsets point from the center to the back of a building. Match the
// working parts, so a hand-built copy and a rotated plan behave alike.
static const int backX[4]={0,1,0,-1},backZ[4]={-1,0,1,0};
static int mill_facing(int x,int y,int z) {
  if (!gift_known(BERRY_BUN) || !pumped_water(x,y,z) || at(x,y+1,z)!=AIR) return -1;
  for(int j=0;j<4;j++) {
    int dx=backX[j],dz=backZ[j];
    if (at(x+dx,y+3,z+dz)!=CLOCK_BLOCK) continue;
    bool free=true;
    for(int h=1;h<=3;h++) for(int i=-1;i<=1;i++) {
      int a=x-dz*i,b=z+dx*i;
      if (i && at(a+dx,y+h,b+dz)!=BOARD) free=false;
      if (at(a,y+h+1,b)!=AIR) free=false;
    }
    if(free) return j;
  }
  return -1;
}
static bool self_sown(int k) {
  if (!gift_known(BERRY_BUN)) return false;
  int x=k%W,z=k/W%W,y=k/(W*W)-1;
  if (at(x,y,z)!=DIRT) return false;
  for(int i=0;i<4;i++)
    if (mill_facing(x+backX[i],y,z+backZ[i])>=0) return true;
  return false;
}
// A festival stage has a glass panel under its music box, a mosaic
// lintel, two matching lamp posts and a pair of glass side rails.
static int stage_facing(int x,int y,int z) {
  int music=at(x,y,z);
  if (!gift_known(MOON_TART) || (music!=MUSIC_ON && music!=MUSIC_BOX) || at(x,y-2,z)!=TILES ||
      at(x,y-1,z)!=GLASS || at(x,y+1,z)!=TILES) return -1;
  for(int j=0;j<4;j++) {
    int dx=backX[j],dz=backZ[j];
    bool stage=true;
    for(int i=-1;i<=1;i+=2) {
      int a=x-dz*i,b=z+dx*i;
      if (at(a,y+1,b)!=LAMP || at(a-dx,y+1,b-dz)!=GLASS ||
          at(a-2*dx,y+1,b-2*dz)!=LAMP) stage=false;
    }
    if(stage) return j;
  }
  return -1;
}
#ifndef HEADLESS
static int shop_facing(int x,int y,int z) {
  if (!gift_known(SUN_TOAST) || at(x,y,z)!=CHEST || at(x,y+1,z)!=SHELF) return -1;
  for(int j=0;j<4;j++) {
    int dx=backX[j],dz=backZ[j];
    bool shop=true;
    for(int i=-1;i<=1;i++) {
      int a=x-dz*i,b=z+dx*i;
      if (i && (!oven(at(a-dx,y,b-dz)) || at(a,y,b)!=BOARD || at(a,y+1,b)!=BOARD)) shop=false;
      if (at(a-2*dx,y+1,b-2*dz)!=AIR) shop=false;
      for(int k=0;k<3;k++) if (at(a-k*dx,y+2,b-k*dz)!=GLASS) shop=false;
    }
    if(shop) return j;
  }
  return -1;
}
#endif
