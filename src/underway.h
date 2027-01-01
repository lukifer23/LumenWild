#pragma once
// The Underway: one route under the east bank, from Glowdeep's east roost
// down to the lowest ground on the island. Coordinates are local to home.
// Every room is a sealed box, so natural caves and the sea stay outside.
// A room's level is the height of the air an explorer stands in.
enum { UNDER_X0=83, UNDER_X1=123, UNDER_Z0=37, UNDER_Z1=82, UNDER_TOP=11 };
enum { GATEHOUSE, DART_HALL, BROKEN_FLOOR, CRUSHERS, BRAZIER_ROOM, DEEP_HALL, DEEP_VAULT, UNDER_ROOMS };
typedef struct { const char *name; U x0,z0,x1,z1,level,roof; } UnderRoom;
static const UnderRoom underRooms[UNDER_ROOMS]={
  {"GATEHOUSE",    85,39, 92,47,7,11}, {"DART HALL",    85,50, 92,64,6,10},
  {"BROKEN FLOOR", 85,67, 92,79,5,10}, {"THE CRUSHERS", 97,63,104,79,4,10},
  {"BRAZIER ROOM",   97,52,104,60,3, 8}, {"THE DEEP HALL",108,52,121,72,2,11},
  {"DEEP VAULT",  111,42,118,48,2, 7}
};
static bool under_site(int x,int y,int z) {
  return x>=UNDER_X0 && x<=UNDER_X1 && z>=UNDER_Z0 && z<=UNDER_Z1 && y>=1 && y<=UNDER_TOP;
}
// The whole place is the same on every island, so it is drawn once into a
// plan. Islands copy it and loading checks against it. 255 is not ours.
static U underPlan[UNDER_TOP+1][UNDER_Z1-UNDER_Z0+1][UNDER_X1-UNDER_X0+1];
static void under_put(int x,int y,int z,int a) {
  if (under_site(x,y,z)) underPlan[y][z-UNDER_Z0][x-UNDER_X0]=a;
}
// Inside faces are x0..x1 and z0..z1. Walls, floor and roof sit around them.
static void under_box(UnderRoom r,int wall,int floor) {
  for (int z=r.z0-1;z<=r.z1+1;z++) for (int x=r.x0-1;x<=r.x1+1;x++) {
    bool edge=x<r.x0 || x>r.x1 || z<r.z0 || z>r.z1;
    for (int y=r.level-1;y<=r.roof;y++) {
      int a=y==r.level-1 ? floor : y==r.roof ? CHAR : edge ? (y==r.level+1 ? BRICK : wall) : AIR;
      under_put(x,y,z,a);
    }
  }
}
// A lit passage two wide and three high. Steps take one block at a time.
static void under_pass(int x,int z,int dx,int dz,int n,int from,int to) {
  for (int i=0;i<n;i++) {
    int span=max(1,n-1),y=from+((to-from)*i+(to>from ? span/2 : -span/2))/span;
    for (int a=-1;a<=2;a++) {
      int u=x+dx*i+(dz ? a : 0),w=z+dz*i+(dx ? a : 0);
      bool side=a<0 || a>1;
      for (int h=-1;h<=3;h++) {
        bool open=!side && h>=0 && h<3;
        if (side && h>=0 && h<3 && !(i>0 && i<n-1)) continue; // Leave room walls to the rooms.
        under_put(u,y+h,w,open ? AIR : h<0 ? TILES : CHAR);
      }
    }
  }
}
// Two by two pads over the pit. A pad drops after someone stands on it.
enum { PAD_Y=4 };
static const struct { U x,z; } padAt[PADS]={{88,70},{86,72},{90,72},{88,74},{85,75},{91,75},{86,77},{89,77},{91,77},{85,69}};
static void draw_underway(void) {
  static bool drawn;
  if (drawn) return;
  drawn=true;
  memset(underPlan,255,sizeof underPlan);
  static const U walls[]={BLOCK,ROCK,ROCK,CHAR,BLOCK,CHAR,BRICK},floors[]={TILES,TILES,BRICK,TILES,TILES,BLOCK,JADE};
  for (int i=0;i<UNDER_ROOMS;i++) under_box(underRooms[i],walls[i],floors[i]);
  under_box((UnderRoom){"LANDING",97,43,98,44,7,10},BLOCK,TILES);
  under_pass(83,43,1,0,2,7,7);     // Glowdeep to the gatehouse
  under_pass(88,48,0,1,2,7,6);     // to the darts
  under_pass(88,65,0,1,2,6,5);     // to the broken floor
  under_pass(93,78,1,0,4,5,4);     // to the crushers
  under_pass(100,62,0,-1,2,4,3);   // to the brazier
  under_pass(105,56,1,0,3,3,2);    // to the deep hall
  under_pass(114,51,0,-1,3,2,2);   // to the vault
  under_pass(97,51,0,-1,7,3,7);    // the shortcut up
  under_pass(96,43,-1,0,4,7,7);    // and back to the gatehouse
  // The pit is two deep, with steps out at the near side.
  for (int z=69;z<=78;z++) for (int x=85;x<=92;x++) {
    under_put(x,1,z,BRICK);
    for (int y=2;y<=PAD_Y;y++) under_put(x,y,z,AIR);
  }
  for (int y=2;y<=4;y++) for (int x=84;x<=93;x++) for (int z=68;z<=79;z++)
    if (x==84 || x==93 || z==68 || z==79) under_put(x,y,z,ROCK);
  for (int i=0;i<2;i++) for (int y=2;y<=3-i;y++) under_put(92,y,69+i,BLOCK);
  for (int i=0;i<PADS;i++) for (int c=0;c<4;c++) under_put(padAt[i].x+c%2,PAD_Y,padAt[i].z+c/2,BOARD);
  // Cover between volleys, lamps and a heavier frame for the boss hall.
  for (int i=0;i<3;i++) for (int side=0;side<2;side++) for (int y=6;y<=8;y++)
    under_put(side ? 90 : 87,y,53+4*i,BLOCK);
  static const U lamps[][3]={{85,8,39},{92,8,39},{85,8,50},{92,8,64},{85,7,67},{92,7,67},{84,7,79},{97,7,79},{104,7,63},
    {97,5,60},{104,5,52},{108,5,52},{121,5,52},{108,5,72},{121,5,72},{111,4,42},{118,4,42},{98,8,42},{95,6,80}};
  for (int i=0;i<LEN(lamps);i++) under_put(lamps[i][0],lamps[i][1],lamps[i][2],LAMP);
  // The way light, both glass gates and three plinths.
  under_put(101,3,52,BLOCK);under_put(101,4,52,WICK);
  for (int y=0;y<3;y++) for (int i=0;i<2;i++) { under_put(93,7+y,43+i,GLASS);under_put(114+i,2+y,50,GLASS); }
  for (int i=0;i<3;i++) under_put(112+2*i+(i>0),2,43,BLOCK);
  for (int i=0;i<4;i++) for (int y=2;y<11;y++) under_put(i&1 ? 118 : 111,y,i&2 ? 69 : 55,y==5 ? LAMP : BRICK);
}
static int under_cell(int x,int y,int z) {
  draw_underway();
  return under_site(x,y,z) ? underPlan[y][z-UNDER_Z0][x-UNDER_X0] : 255;
}
// The few cells that move. Everything else never changes.
enum { PAD_DROP=20, PAD_BACK=130, WAY_OPEN=1, VAULT_OPEN=2, WAY_LIGHT=PADS, WAY_GATE, VAULT_GATE };
static int under_part(int x,int y,int z) {
  if (y==PAD_Y) for (int i=0;i<PADS;i++)
    if (x>=padAt[i].x && x<padAt[i].x+2 && z>=padAt[i].z && z<padAt[i].z+2) return i;
  if (x==101 && y==4 && z==52) return WAY_LIGHT;
  if (x==93 && y>=7 && y<10 && (z==43 || z==44)) return WAY_GATE;
  if (z==50 && y>=2 && y<5 && (x==114 || x==115)) return VAULT_GATE;
  return -1;
}
static int under_want(const Under *u,int x,int y,int z) {
  int i=under_part(x,y,z);
  if (i<0) return under_cell(x,y,z);
  if (i<PADS) return u->fall[i]>PAD_DROP ? AIR : BOARD;
  if (i==WAY_LIGHT) return u->opened&WAY_OPEN ? WICK_LIT : WICK;
  return u->opened&(i==WAY_GATE ? WAY_OPEN : VAULT_OPEN) ? AIR : GLASS;
}
static bool in_under(int x,int y,int z) { return s.under.built && under_cell(x,y,z)!=255; }
static bool valid_under_blocks(const State *t,const U *blocks) {
  if (!t->under.built) return true;
  int w=side_of(t);
  for (int y=1;y<=UNDER_TOP;y++) for (int z=UNDER_Z0;z<=UNDER_Z1;z++) for (int x=UNDER_X0;x<=UNDER_X1;x++)
    if (under_cell(x,y,z)!=255 && blocks[x+z*w+y*w*w]!=under_want(&t->under,x,y,z)) return false;
  return true;
}
static void install_underway(State *t,U *blocks) {
  int w=side_of(t);
  for (int y=1;y<=UNDER_TOP;y++) for (int z=UNDER_Z0;z<=UNDER_Z1;z++) for (int x=UNDER_X0;x<=UNDER_X1;x++) {
    int a=under_cell(x,y,z);
    if (a!=255) blocks[x+z*w+y*w*w]=a;
  }
  t->under.built=1;
}
