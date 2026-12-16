#pragma once
// The starter island stays at X0..127 Z0..127. The other three quadrants
// use local coordinates, with the landing always at (64, 12) and the light
// at (64, 64). This works on the copy scratch buffer as well as a live map.
enum { SAFFRON, FEN, GLACIER, JADE_HILLS, CINDER_RIFT, REEF };
typedef struct {
  const char *name;
  int surface, rock, trim, flag;
  D color;
} Coast;
static const Coast coasts[THEMES]={
  {"SAFFRON RIM", SAND, BRICK, COPPER, ROSE, 0xffb45f},
  {"LUMEN FEN", GRASS, ROCK, JADE, WOOL, 0x65e3ac},
  {"GLACIER BAY", SNOW, ICE, GLASS, TILES, 0x98edff},
  {"JADE RISE", GRASS, DIRT, LOG, JADE, 0xbbe868},
  {"EMBER GORGE", CHAR, ROCK, BRICK, COPPER, 0xff8664},
  {"ROSE REEF", SAND, JADE, ROSE, ROSE, 0xff90bc}
};
static const U archipelago[GEOLOGIES][SHORES]={
  {SAFFRON,FEN,GLACIER}, {REEF,JADE_HILLS,CINDER_RIFT},
  {GLACIER,REEF,SAFFRON}, {JADE_HILLS,SAFFRON,FEN},
  {CINDER_RIFT,GLACIER,JADE_HILLS}, {FEN,CINDER_RIFT,REEF}
};
static const char *isles[GEOLOGIES]={"DAWNTIDE","WILD BLOOM","POLAR SUN","GREEN SPAN","ASH AND ICE","MOON CORAL"};
static int shore_id(int x,int z) {
  return z<128 ? (x<128 ? -1 : 0) : x<128 ? 2 : 1;
}
static int shore_x(int i,int u,int d) { return !i ? 128+d : i==1 ? 128+u : u; }
static int shore_z(int i,int u,int d) { return !i ? u : 128+d; }
static int shore_u(int i,int x,int z) { return (i ? x : z)&127; }
static int shore_d(int i,int x,int z) { return (i ? z : x)&127; }
static int coast_kind(int layout,int i) { return archipelago[layout-1][i]; }
typedef struct { U *blocks; int i,kind; D seed; } Plot;
static void put_plot(const Plot *g,int u,int y,int d,int block) {
  if ((unsigned)u>=128 || (unsigned)d>=128 || (unsigned)y>=H) return;
  int x=shore_x(g->i,u,d), z=shore_z(g->i,u,d);
  g->blocks[x+(y*WIDE_SIDE+z)*WIDE_SIDE]=block;
}
static void plot_post(const Plot *g,int u,int d,int y,int end,int block) {
  for (;y<=end;y++) put_plot(g,u,y,d,block);
}
// Terrain height is the occupied surface, not the walker's foot height.
// A low apron of water separates every outer island from its neighbors.
static int coast_height(int kind,D seed,int u,int d) {
  float dx=u-64, dz=d-64, r=sqrtf(dx*dx+dz*dz);
  float a=field(u,d,18,seed), b=field(u,d,8,seed+17), c=field(u,d,29,seed+383);
  float h=17+6*a+3*b;
  switch(kind) {
    case SAFFRON: h=17+3*b+3*fl(6*fmaxf(0,a-.31f)); break;
    case FEN: h=13.5f+3*a+4*c+2*b; break;
    case GLACIER: h=15+3*b+18*a*c; break;
    case JADE_HILLS: h=15+2*fl(6*a+1.5f*c); break;
    case CINDER_RIFT: h=16+5*b+17*fabsf(c-.5f)+5*a-8*fmaxf(0,1-fabsf(dx+8*b-7)*.22f); break;
    case REEF: h=16+3*b+3*a-5*fmaxf(0,1-fabsf(r-29+9*c)*.18f); break;
  }
  float coast=53-9*(c-.5f)-6*(b-.5f);
  h=fminf(h,15+(coast-r)*.95f);
  // Grade the tree line down to the roads instead of slicing a deep
  // trench through a cliff. Leave the coves outside the pier open.
  int edge=min(max(abs(u-64)-3,max(18-d,d-106)),
               max(abs(d-64)-3,max(21-u,u-107)));
  edge=min(edge,max(abs(u-28),abs(d-64))-8);
  edge=min(edge,max(abs(u-100),abs(d-64))-7);
  edge=min(edge,max(abs(u-64),abs(d-64))-7);
  int grade=16+(d>=25)+(d>=36)+(d>=47);
  if (edge<13) {
    float blend=smooth(limit(edge/13.f,0,1));
    h=grade+.2f+(h-grade)*blend;
  }
  // Leave a navigable channel around the outer coastline. Even the
  // shallowest reef must stay under the skiff along the race course.
  int rim=min(min(u,d),min(127-u,127-d));
  h=fminf(h,4+rim);
  return max(6+(int)(b*4),min(33,fl(h)));
}
static void sprout_coast(const Plot *g,int u,int y,int d,D key) {
  int size=3+((key>>8)%5);
  switch(g->kind) {
    case SAFFRON:
      if (key&0x1000) { // Saguaro
        plot_post(g,u,d,y,y+size,JADE);
        for (int k=-1;k<=1;k+=2) {
          put_plot(g,u+k,y+1,d,JADE);
          plot_post(g,u+2*k,d,y+1,y+2+(k>0),JADE);
        }
        put_plot(g,u,y+size+1,d,BLOOM);
      } else { // Sandstone bridges
        for (int k=-4;k<=4;k++) {
          int h=y+5-(k*k)/6;
          plot_post(g,u+k,d,abs(k)==4 ? y-7 : h-1,h,abs(k)%2 ? BRICK : COPPER);
          put_plot(g,u+k,h+1,d,SAND);
        }
      }
      break;
    case FEN:
      plot_post(g,u,d,y,y+size-1,WOOL);
      for (int x=-3;x<=3;x++) for(int z=-3;z<=3;z++) {
        int r=x*x+z*z;
        if (r>10) continue;
        int h=y+size-(r>=4)-(r>=8);
        put_plot(g,u+x,h,d+z,(x-z)%4 ? (key&0x8000 ? ROSE : JADE) : WOOL);
        if ((x==0 || z==0) && r==4) put_plot(g,u+x,h-1,d+z,LAMP);
      }
      break;
    case GLACIER:
      if (key&0x4000) {
        for (int k=-1;k<=1;k++) {
          int h=y+size+2-abs(k)*4;
          plot_post(g,u+k,d,y-2,h,ICE);
          put_plot(g,u+k,h+1,d,SNOW);
        }
      } else {
        plot_post(g,u,d,y,y+size+1,LOG);
        for (int k=1;k<=4;k++) for (int x=-2;x<=2;x++) for(int z=-2;z<=2;z++) {
          int r=abs(x)+abs(z);
          if (r && r<=1+k/2) put_plot(g,u+x,y+size+2-k,d+z,k%2 ? SNOW : LEAF);
        }
        put_plot(g,u,y+size+2,d,SNOW);
      }
      break;
    case JADE_HILLS:
      for (int k=-1;k<=1;k++) {
        int h=y+size+2-abs(k);
        for(int a=y-3;a<=h;a++) put_plot(g,u+2*k,a,d+k,(a+k)%4 ? JADE : LOG);
        for(int m=-1;m<=1;m++) put_plot(g,u+2*k+m,h+1-abs(m),d+k,LEAF);
      }
      break;
    case CINDER_RIFT:
      for(int k=-1;k<=1;k++) {
        int h=y+size-2*abs(k);
        plot_post(g,u+k,d,y-3,h,CHAR);
        put_plot(g,u+k,h+1,d,k ? BRICK : LAMP);
        if (!k) put_plot(g,u,h+2,d,COPPER);
      }
      break;
    case REEF:
      for(int k=-1;k<=1;k++) {
        plot_post(g,u+k,d,y-2,y+1,JADE);
        int h=y+size-abs(k);
        plot_post(g,u+2*k,d,y+1,h,ROSE);
        put_plot(g,u+2*k,h+1,d,WOOL);
        put_plot(g,u+2*k,h,d+1,ROSE);
        put_plot(g,u+2*k,h,d-1,ROSE);
      }
      break;
  }
}
static void coast_terrain(const Plot *g) {
  U heights[128][128];
  Coast theme=coasts[g->kind];
  for(int d=0;d<128;d++) for(int u=0;u<128;u++) {
    int h=heights[d][u]=coast_height(g->kind,g->seed,u,d);
    D key=noise(u,d,g->seed);
    for (int y=0;y<=max(SEA_LINE-1,h);y++) {
      int tile=ROCK;
      if (!y) tile=ROOT;
      else if (y>h) tile=SEA;
      else if (y==h) tile=h<16 ? (g->kind==REEF && key%11==0 ? ROSE : SAND) : theme.surface;
      else if (y>h-4) tile=theme.rock;
      else if (g->kind==SAFFRON && y%5<2) tile=y%5 ? SAND : BRICK;
      else if (g->kind==CINDER_RIFT && y%4) tile=CHAR;
      else if ((hash(key+y)&63)==0) tile=y<10 ? STAR : COPPER;
      put_plot(g,u,y,d,tile);
    }
    if (h>15 && key%10==0 && theme.surface==GRASS)
      put_plot(g,u,h+1,d,key%30 ? BLOOM : BUSH);
  }
  // One candidate in each cell keeps the silhouettes separated and the
  // paths through the forest traversable even on very dense seeds.
  for (int d=12;d<116;d+=8) for(int u=12;u<116;u+=8) {
    D key=noise(u,d,g->seed+345);
    int x=u+key%4,z=d+((key>>6)%4),h=heights[z][x];
    if (min(min(x,z),min(127-x,127-z))<15 || h<(g->kind==REEF ? 12 : 16) || h>31 || key%5==0 ||
        abs(x-64)<8 || abs(z-64)<8) continue;
    sprout_coast(g,x,h+1,z,key);
  }
}
// Every road and entrance has a height contract. Preserve the area above
// each path as well as the surface, even through tall mesas and canopies.
static void coast_pave(const Plot *g,int u,int d,int h,int material) {
  plot_post(g,u,d,1,h-1,ROCK);
  put_plot(g,u,h,d,material);
  plot_post(g,u,d,h+1,H-1,AIR);
}
static void jetty(const Plot *g) {
  for(int d=9;d<=64;d++) {
    int h=SEA_LINE+(d>=18)+(d>=25)+(d>=36)+(d>=47), w=d<18 ? 5 : 3;
    for(int x=-w;x<=w;x++) {
      int u=64+x;
      int tile=d<=21 ? BOARD : abs(x)==3 ? coasts[g->kind].trim : SAND;
      if (abs(x)<=1 && d%6==0) tile=TILES;
      if (d<18 && abs(x)<=2) tile=QUAY;
      coast_pave(g,u,d,h,tile);
      if (abs(x)==w && (d==9 || d%8==0)) {
        plot_post(g,u,d,h+1,h+2,LOG);
        put_plot(g,u,h+3,d,LAMP);
      }
    }
  }
  // A colored gateway and pennants are readable from the water.
  int flag=coasts[g->kind].flag;
  for(int k=-1;k<=1;k+=2) {
    plot_post(g,64+k*3,20,17,23,LOG);
    put_plot(g,64+k*3,24,20,LAMP);
    plot_post(g,64+k*4,11,16,21,LOG);
    for(int n=1;n<=3;n++) plot_post(g,64+k*(4+n),11,19+(n==2),21,flag);
  }
  for(int x=-4;x<=4;x++) {
    put_plot(g,64+x,22,20,flag);
    put_plot(g,64+x,23,20,CHAR);
  }
  put_plot(g,64,21,20,LAMP);
}
static void light_square(const Plot *g) {
  Coast t=coasts[g->kind];
  for (int d=-7;d<=7;d++) for (int u=-7;u<=7;u++) {
    int r=max(abs(u),abs(d)), x=64+u,z=64+d;
    coast_pave(g,x,z,19,r<3 ? QUAY : r==5 ? t.trim : r==7 ? TILES : BLOCK);
    if (abs(u)==6 && abs(d)==6) {
      plot_post(g,x,z,20,23,LOG);
      put_plot(g,x,24,z,LAMP);
    }
    if (abs(u)==2 && abs(d)==2) {
      for(int y=20;y<=33;y++) put_plot(g,x,y,z,y%6<3 ? WOOL : t.flag);
      put_plot(g,x,34,z,LAMP);
    }
    if (r<=2) {
      put_plot(g,x,25,z,CHAR);
      put_plot(g,x,32,z,t.trim);
      if (r==2 && u*d==0) plot_post(g,x,z,26,31,GLASS);
    }
    if (r<=3) {
      put_plot(g,x,33,z,CHAR);
      put_plot(g,x,38,z,t.flag);
    }
    if (r<=1) {
      put_plot(g,x,39,z,CHAR);
      if (r) plot_post(g,x,z,34,37,GLASS);
    }
  }
  put_plot(g,64,20,64,QUAY);
  put_plot(g,64,21,64,LIGHTHOUSE);
  plot_post(g,64,64,26,31,t.flag);
  plot_post(g,64,64,34,37,QUAY);
  plot_post(g,64,64,40,41,LOG);
  for(int i=1;i<=3;i++) put_plot(g,64+i,41,64,t.flag);
}
static void ascent(const Plot *g) {
  Coast t=coasts[g->kind];
  for (int d=-8;d<=8;d++) for (int u=-8;u<=8;u++) {
    int r=max(abs(u),abs(d)), x=28+u,z=64+d;
    coast_pave(g,x,z,19,r<7 ? QUAY : t.trim);
    if (r<=2) {
      plot_post(g,x,z,20,33,abs(u)==1 && abs(d)==1 ? GLASS : t.trim);
      put_plot(g,x,34,z,QUAY);
    }
  }
  // Clockwise stair. The final landing crosses the start well overhead.
  // Two blocks of tread per riser, three wide, no precision jumps.
  for(int k=0;k<=32;k++) {
    int a=k/8, b=k%8;
    int u=(int[]){4,4-b,-4,-4+b,4}[a];
    int d=(int[]){-4+b,4,4-b,-4,-4}[a];
    int h=19+k/2;
    for(int j=-1;j<=1;j++) {
      int x=28+u+(a%2 ? 0 : j), z=64+d+(a%2 ? j : 0);
      put_plot(g,x,h,z,QUAY);
      if (!b && j==0) put_plot(g,x,h-1,z,LAMP);
    }
  }
  // The bright stripe follows the tower entrance from the crossroad.
  for(int d=60;d<=64;d++) put_plot(g,36,19,d,TILES);
  for(int u=32;u<=36;u++) for(int d=59;d<=61;d++)
    put_plot(g,u,19,d,d==60 ? TILES : QUAY);
  // Inner bridge at the top. The central plinth is just one step up.
  for(int u=30;u<=32;u++) for(int d=61;d<=62;d++)
    put_plot(g,u,35,d,QUAY);
  put_plot(g,28,35,64,QUAY);
  put_plot(g,28,36,64,LENS);
}
static void prism_square(const Plot *g,int bits) {
  Coast t=coasts[g->kind];
  for (int u=93;u<=107;u++) for(int d=57;d<=71;d++) {
    int r=max(abs(u-100),abs(d-64));
    coast_pave(g,u,d,19,r==7 ? t.trim : r==5 ? TILES : QUAY);
    if (abs(u-100)==5 && abs(d-64)==5) {
      plot_post(g,u,d,20,25,t.flag);
      put_plot(g,u,26,d,LAMP);
    }
    if (r==6) put_plot(g,u,25,d,CHAR);
  }
  for (int n=0;n<3;n++) {
    int u=97+3*n;
    put_plot(g,u,20,64,QUAY);
    put_plot(g,u,21,64,bits&(1<<n) ? GLEAM : PRISM);
    put_plot(g,u,24,64,t.trim);
  }
}
static void salt_mine(const Plot *g) {
  int wall=coasts[g->kind].trim;
  for(int d=72;d<=105;d++) {
    int h=19-min(11,(d-72)/2), w=d<96 ? 3 : 5;
    for(int u=64-w;u<=64+w;u++) {
      int edge=abs(u-64)==w || d==105;
      coast_pave(g,u,d,h,QUAY);
      if (d>=81) {
        plot_post(g,u,d,h+5,19,ROCK);
        put_plot(g,u,h+5,d,QUAY);
        put_plot(g,u,20,d,coasts[g->kind].surface);
      }
      if (edge) {
        plot_post(g,u,d,h+1,max(20,h+4),d%4 ? wall : QUAY);
        if (d%4==0) put_plot(g,u,h+2,d,LAMP);
      } else if (d==86 || d==93) plot_post(g,u,d,h+1,h+4,VEIN);
      else if (u==64 && d>=81 && d%4==0) put_plot(g,u,h+4,d,LAMP);
    }
  }
  put_plot(g,64,9,100,QUAY);
  put_plot(g,64,10,100,LENS);
}
#include "moonpath.h"
#include "moonwall.h"
#include "moonrules.h"
static void draw_shore(State *t,U *data,int i) {
  Plot g={data,i,coast_kind(t->far.layout,i),hash(t->seed+157*i+319*t->far.layout)};
  int bits=t->far.drums[i]=1+hash(g.seed)%6;
  coast_terrain(&g);
  jetty(&g);
  for(int u=36;u<=93;u++) for(int d=61;d<=67;d++) {
    int edge=d==61 || d==67;
    coast_pave(&g,u,d,19,edge ? coasts[g.kind].trim : u%6 ? SAND : TILES);
    if (edge && u%9==3) {
      plot_post(&g,u,d,20,21,LOG);
      put_plot(&g,u,22,d,LAMP);
    }
  }
  ascent(&g);
  prism_square(&g,bits);
  light_square(&g);
  salt_mine(&g);
}
#include "skyports.h"
static int wide_cell(int k) {
  if ((unsigned)k>=HOME_SIDE*HOME_SIDE*H) return 0;
  return k%128 + WIDE_SIDE*((k/128)%128 + WIDE_SIDE*(k/(128*128)));
}
static bool expand_terrain(State *t,U *data,int layout,int rules) {
  if (layout<1 || layout>GEOLOGIES || t->far.layout || (rules&~WORLD_RULES)) return false;
  // Copy back-to-front before clearing any of the newly allocated space.
  for (int y=H-1;y>=0;y--) for(int z=127;z>=0;z--)
    memmove(data+(y*256+z)*256,data+(y*128+z)*128,128);
  for(int y=0;y<H;y++) for(int z=0;z<256;z++) {
    int x=z<128 ? 128 : 0;
    memset(data+(y*256+z)*256+x,AIR,256-x);
  }
  t->far=(Voyage){.layout=layout,.rules=rules};
  for (int j=0;j<4;j++) t->parcel[j]=wide_cell(t->parcel[j]);
  for (int j=0;j<TANK_LIMIT;j++) {
    D slot=t->tides.tank[j];
    if (slot) t->tides.tank[j]=(slot&~TANK_CELL) | wide_cell(slot&TANK_CELL);
  }
  for (int j=0;j<N;j++) {
    Player *p=t->p+j;
    if (p->aim>0) p->aim=wide_cell(p->aim);
    t->anglers[j].cell=wide_cell(t->anglers[j].cell);
    if (t->waypoint[j]) set_pin(t,j,wide_cell(t->waypoint[j]-1)+1);
    if ((rules&SUPPLIES) && t->mode!=2) {
      p->inv[FOOD]=min(999,p->inv[FOOD]+4);
      p->inv[BOARD]=min(999,p->inv[BOARD]+48);
      p->inv[LAMP]=min(999,p->inv[LAMP]+12);
      p->inv[PICK]=max(1,p->inv[PICK]);
    }
  }
  for (int j=0;j<SHORES;j++) draw_shore(t,data,j);
  return true;
}
static bool expand_world_kind(int layout,int rules,bool ports,bool hollows) {
  if (!expand_terrain(&s,world,layout,rules)) return false;
  if(hollows) carve_hollows(&s,world);
  W=side_of(&s);
  bool ok=!ports || raise_ports(&s,world);
  refresh_sky();
  return ok;
}
static bool expand_world(int layout,int rules) {
  return expand_world_kind(layout,rules,true,true);
}
