#pragma once
// A clear arrival court for each direction. Blue cardinal lanes lead
// back to the same lamp from both sides of every obstacle.
typedef struct {
  const char *name,*tip;
  int base,stone,trim,cap;
  D light,ink;
} WatchSite;
static const WatchSite watchSites[WATCH_SITES]={
  {"APPLE GREEN","STAY CLOSE AND GUARD THE LAMP",GRASS,LOG,ROSE,LEAF,0xffad59,0x39634f},
  {"TIDE ARCADE","USE THE ARCHES TO BREAK SIGHT",SAND,QUAY,JADE,TILES,0x51f8db,0x285e74},
  {"SNOW COURT","JUMP THE LOW BANKS TO INTERCEPT",SNOW,BLOCK,ICE,SNOW,0x92cfff,0x3e547d},
  {"STAR KEEP","HOLD THE GAPS BETWEEN TOWERS",CHAR,BRICK,COPPER,GLASS,0xe19ffa,0x674075}
};
static const char *watchWind[]={"NORTH","EAST","SOUTH","WEST"};
static const int gateX[]={0,1,0,-1},gateZ[]={-1,0,1,0};
static V watch_gate(int i,int distance,int shift) {
  V p=watch_center();
  p.x+=gateX[i]*distance-gateZ[i]*shift;
  p.z+=gateZ[i]*distance+gateX[i]*shift;
  return p;
}
// A doubled Eclipse gate should show two lights on the map and arch.
static V watch_marker(int j) {
  int side=0;
  for(int i=0;i<WATCH_SLOTS;i++) if(i!=j && watchRun.gates[i]==watchRun.gates[j]) {
    side=i<j ? 1 : -1;
    break;
  }
  return watch_gate(watchRun.gates[j]-1,WATCH_WALL-1,side);
}
// Construct from integer coordinates so the selector diagram and
// physical geometry always agree. Only player cover uses BOARD.
static int watch_tile(const WatchSite *t,int x,int y,int z) {
  int site=(int)(t-watchSites);
  int a=abs(x),b=abs(z),r=max(a,b),u=min(a,b);
  if(y<-1) return ROCK;
  if(y<0) {
    if(r>=WATCH_WALL) return t->stone;
    if(!u) return r==1 || r==8 ? BEAM : r%2 ? TILES : t->trim;
    if(a+b==3 || r==8 || (r==4 && u==4)) return t->trim;
    if(site==1 && u>=4 && r==7) return GLASS;
    if(site==3 && (u==2 || r==7)) return TILES;
    return t->base;
  }
  if(!r) return !y ? QUAY : y==1 ? BEAM : AIR;
  if(r==WATCH_WALL) {
    if(u==2 || u==7 || u==10) {
      if(y>6) return AIR;
      return y==6 ? t->cap : y==5 || y==1 ? t->trim : y==3 ? BEAM : t->stone;
    }
    // A three-high barricade plus a nearby tower makes a launch
    // point. Glaze the parapet so even a running jump meets a wall.
    if(y>6) return AIR;
    if(y==6) return u%3==0 ? t->stone : AIR;
    if(y==5) return u%3==0 ? t->trim : GLASS;
    if(!u) return y==2 ? BEAM : y==3 ? t->trim : t->stone;
    if(y==4) return t->cap;
    if(y==0 || y==3) return u==1 ? t->trim : t->stone;
    return u==1 ? CHAR : GLASS;
  }
  if(r>WATCH_WALL) return AIR;
  if(r==9 && u<=2 && y==4) return u==2 ? t->stone : t->cap;
  if(r==9 && u==2 && y<=3) return y==2 ? BEAM : t->stone;
  if(r>=8 || y>5) return AIR;
  switch(site) {
  case 0:
    // Four fruit trees and split beds leave a broad beginner's lawn.
    if(u==5 && r==5 && y<3) return LOG;
    if(u>=4 && r<=6 && y>=3 && (y<=4 || (u==5 && r==5)))
      return y==3 && (x+2*z+30)%5==1 ? ROSE : LEAF;
    if(!y && r==6 && u==2) return LEAF;
    break;
  case 1:
    // Four vaulted passages with an open center under each span.
    if(r==5 && u<=3) {
      if(u==3 && y<=4) return y==2 ? JADE : QUAY;
      if(y==3) return u==0 ? BEAM : QUAY;
      if(y==4) return JADE;
    }
    if(r==4 && u==2 && !y) return TILES;
    if(r==7 && u==7 && y<3) return y==2 ? BEAM : JADE;
    break;
  case 2:
    // Offset banks, with a one-block step into the firing positions.
    if(r==4 && (u==2 || u==3) && !y) return SNOW;
    if(r==5 && u==3 && y<2) return ICE;
    if(r==6 && u==6 && y<=3) return y==2 ? BEAM : GLASS;
    if(!y && u==5 && r==6) return BLOCK;
    break;
  case 3:
    // Broken stone yards. Ground-level paths loop round the keeps.
    if(r==4 && u==3 && y<4) return y==3 ? COPPER : y==2 ? BEAM : BRICK;
    if(r==3 && u==3 && y<2) return CHAR;
    if(r==6 && u>=2 && u<=4 && y<2) return y==1 ? COPPER : BRICK;
    if(r==7 && u==7 && y<5) return y==4 ? BEAM : BRICK;
    break;
  }
  return AIR;
}
static void build_watch(int site) {
  for(int z=-11;z<=11;z++) for(int x=-11;x<=11;x++) for(int y=-2;y<H-RING_Y;y++)
    put(RING_X+x,RING_Y+y,RING_Z+z,watch_tile(watchSites+site,x,y,z));
  refresh_sky();
}
