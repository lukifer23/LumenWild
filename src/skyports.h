#pragma once
// A whole port fits in an air column above an outer channel. Coordinates
// below are east (+x) and south (+z) of the center, even on the east isle
// where road coordinates are transposed. Board looking north.
enum { PORT_RADIUS=13, KEEL=32, DECK_Y=35, SKY_FEET=36, PORT_WALL=40 };
typedef struct { int x,z; } Tile;
typedef struct {
  const char *name,*guide,*role,*rumor,*how,*tip;
  D cloth,trim;
  int rim,stone;
  Tile mark[3];
} CloudPort;
static const CloudPort ports[]={
  {"SUN LOOM","SURI","SUNSMITH","MY OLD LIGHT PATH NEEDS A TURN.",
   "L2 TURN EACH MIRROR TO FEED THE NEXT","LEAD THE BEAM TO THE GOLD CUP",
   0xdf5843,0xffce53,BRICK,SAND,{{-8,6},{-8,-6},{8,-6}}},
  {"LILY STEPS","MINT","BOATWRIGHT","THE LILIES ARE BLOOMING AGAIN.",
   "RUN AND JUMP BETWEEN THE LILY PADS","CLIMB THE STEMS WITH A IF YOU FALL",
   0x308963,0xf9b4da,LEAF,JADE,{{-8,5},{-4,-7},{8,-3}}},
  {"FROST RUN","TAVI","ICE SCOUT","CAN YOU READ THE LINES IN ICE?",
   "FLICK TO SLIDE UNTIL YOU HIT A WALL","PASS OVER ALL THREE LIGHTS",
   0x447dbf,0x92f6ff,ICE,SNOW,{{-8,0},{0,-8},{8,4}}},
  {"JADE MAZE","NORI","GROVE TENDER","EVERY SEED GROWS ITS OWN MAZE.",
   "FIND THE LIGHTS INSIDE THE HEDGES","LOOK FOR THE GOLD SPIRES",
   0x50894a,0xc6ed69,LEAF,GRASS,{{-9,9},{-9,-9},{9,-9}}},
  {"EMBER MILL","ASH","GLASSBLOWER","EVEN A FURNACE HAS A RHYTHM.",
   "STAND ON A MARK WHILE ITS VENTS ARE COOL","RED JETS ADD TIME   JUMP OR MOVE",
   0x803857,0xff8a48,BRICK,CHAR,{{-8,4},{0,-8},{8,4}}},
  {"CORAL DEEP","CORI","REEF DIVER","THE TIDE HID THREE LOST PEARLS.",
   "B DIVE THROUGH THE LOW ARCHES","TOUCH THREE PEARLS   A RISE FOR AIR",
   0x1c8093,0xff92aa,ROSE,JADE,{{-8,4},{0,-8},{8,4}}}
};
_Static_assert(LEN(ports)==THEMES,"a flight for every shore");
static Tile port_center(int i,int site) {
  return (Tile){(i==2 ? 0 : 128)+(site&1 ? 16 : 111),
                (i==0 ? 0 : 128)+(site<=2 ? 16 : 111)};
}
static inline Tile cloud_center(int i) { return port_center(i,s.cloud.site[i]); }
static inline int port_kind(int i) { return coast_kind(s.far.layout,i); }
static int port_of(const State *t,int x,int y,int z) {
  if (y<KEEL || !t->cloud.site[0]) return -1;
  int i=shore_id(x,z);
  if (i<0) return -1;
  Tile c=port_center(i,t->cloud.site[i]);
  return abs(x-c.x)<=PORT_RADIUS && abs(z-c.z)<=PORT_RADIUS ? i : -1;
}
static int sky_berth(int x,int y,int z) { return x+(z+y*WIDE_SIDE)*WIDE_SIDE; }
static bool empty_sky(const State *t,const U *data,int i,int site) {
  Tile c=port_center(i,site);
  for(int j=0;j<N;j++) {
    V q=t->p[j].pos;
    if (q.y>=KEEL-2 && fabsf(q.x-c.x-.5f)<15 && fabsf(q.z-c.z-.5f)<15) return false;
  }
  for(int j=0;j<M;j++) {
    V q=t->crit[j].pos;
    if (q.y>=KEEL-2 && fabsf(q.x-c.x-.5f)<15 && fabsf(q.z-c.z-.5f)<15) return false;
  }
  for (int y=KEEL;y<H;y++) for(int z=-PORT_RADIUS;z<=PORT_RADIUS;z++)
    for (int x=-PORT_RADIUS;x<=PORT_RADIUS;x++)
      if(data[sky_berth(c.x+x,y,c.z+z)]) return false;
  return true;
}
typedef struct { Tile c; int theme; U *data; } Mooring;
static void mast(Mooring g,int x,int z,int bottom,int top,int a) {
  if (abs(x)>PORT_RADIUS || abs(z)>PORT_RADIUS || bottom<KEEL || top>=H) return;
  for(int y=bottom;y<=top;y++) g.data[sky_berth(g.c.x+x,y,g.c.z+z)]=a;
}
static void deck_tile(Mooring g,int x,int z,int y,int a) { mast(g,x,z,y,y,a); }
static void skyline_post(Mooring g,int x,int z,int top) {
  const CloudPort *port=ports+g.theme;
  mast(g,x,z,36,top-2,LOG);
  mast(g,x,z,top-1,top,port->rim);
  deck_tile(g,x,z,top+1,LAMP);
}
static void shipyard(Mooring g) {
  int theme=g.theme;
  const CloudPort *p=ports+theme;
  for(int z=-13;z<=13;z++) for(int x=-13;x<=13;x++) {
    int r=max(abs(x),abs(z)),l=abs(x)+abs(z);
    if (l>22) continue;
    bool rim=r==13 || l==22;
    int stone=rim ? QUAY : theme==GLACIER ? ICE : p->stone;
    // Hull, ring and an open sky. High glass sections let the sun in.
    if (!rim && (theme==REEF || theme==FEN)) {
      deck_tile(g,x,z,32,theme==REEF ? (x+z)%6 ? SAND : ROSE : JADE);
      mast(g,x,z,33,theme==REEF ? 38 : 33,SEA);
    } else {
      mast(g,x,z,rim ? 32 : 34,34,QUAY);
      deck_tile(g,x,z,35,stone);
    }
    if (rim) {
      bool beam=l==22 || l%4==1;
      // Solid ice is a light baffle at the rink edge. The overhead
      // camera must not see animated ocean tiles outside the hull.
      mast(g,x,z,36,39,beam || theme==GLACIER ? p->rim : GLASS);
      deck_tile(g,x,z,40,beam ? LAMP : QUAY);
      if (r==13 && l==22) skyline_post(g,x,z,44);
      if (r==13 && l==13) {
        skyline_post(g,x,z,45);
        for(int n=1;n<=3;n++) mast(g,x+(z ? n : 0),z+(z ? 0 : n),43+(n==2),45,p->rim);
      }
    }
  }
  // Twin signal lights mark the way back to the ferry platform.
  skyline_post(g,-3,12,41); skyline_post(g,3,12,41);
}
// Three pillars guide a horizontal ray to the last receiver.
static void loom(Mooring g) {
  for(int x=-8;x<=8;x++) {
    deck_tile(g,x,6,35,TILES); deck_tile(g,x,-6,35,TILES);
  }
  for(int z=-6;z<=6;z++) for(int x=-8;x<=8;x+=16) deck_tile(g,x,z,35,TILES);
  for(int i=0;i<5;i++) {
    Tile q=i<3 ? ports[SAFFRON].mark[i] : (Tile){i==3 ? 0 : 8,6};
    deck_tile(g,q.x,q.z,36,i==3 ? LAMP : BRICK);
    deck_tile(g,q.x,q.z,37,i<3 ? MIRROR : SUN_CUP);
  }
  for (int j=-1;j<=1;j+=2) {
    for(int z=-9;z<=9;z+=6) {
      skyline_post(g,j*10,z,41);
      deck_tile(g,j*10,z,36,BRICK);
    }
    for(int z=-10;z<=10;z++) deck_tile(g,10*j,z,40,BLOCK);
  }
  for (int j=-2;j<=2;j++) {
    for(int x=-2;x<=2;x++) deck_tile(g,x,j,35,max(abs(x),abs(j))==2 ? TILES : COPPER);
    mast(g,j,-11,36,39-abs(j),BRICK);
    deck_tile(g,j,-11,40-abs(j),j ? COPPER : LAMP);
  }
}
static void garden_steps(Mooring g) {
  // One-tile gaps, broad landings. Ladders return to the start or a
  // stepping stone, never to the light on top of a flower.
  static const Tile pods[]={{0,10},{-4,9},{-8,9},{-8,5},{-8,1},{-8,-3},
    {-8,-7},{-4,-7},{0,-7},{4,-7},{8,-7},{8,-3},{8,1},{8,5},{4,5},{0,5}};
  for(int i=0;i<LEN(pods);i++) {
    Tile q=pods[i];
    for(int x=-1;x<=1;x++) for(int z=-1;z<=1;z++) {
      deck_tile(g,q.x+x,q.z+z,35,x && z ? JADE : LEAF);
      if(!(x||z)) mast(g,q.x,q.z,33,34,LOG);
    }
    if (i%4==0) {
      int dz=q.z>=5 ? -1 : 1;
      mast(g,q.x,q.z+2*dz,33,35,STEPS);
    }
  }
  for(int d=-1;d<=1;d+=2) {
    for(int i=-1;i<=1;i++) {
      mast(g,i*3,d*2,33,37+abs(i),LOG);
      for(int x=-1;x<=1;x++) for(int z=-1;z<=1;z++)
        deck_tile(g,i*3+x,d*2+z,38+abs(i),x||z ? LEAF : ROSE);
      deck_tile(g,i*3,d*2,39+abs(i),LAMP);
    }
  }
}
// Stops have to work from every square, including a guest's alternate
// starting lane or a stop caused by a close call with another skater.
static const U ice_layouts[][4]={
  {1,6,9,12}, {5,12,14,18}, {3,7,17,24}, {1,12,14,15},
  {0,14,18,20}, {5,11,17,20}, {3,11,15,24}, {1,7,14,17}
};
static int ice_layout(D seed) { return hash(seed+317)%LEN(ice_layouts); }
static bool rink_stop(int layout,int x,int z) {
  if (abs(x)>8 || abs(z)>8) return true;
  int n=(z+8)/4*5+(x+8)/4;
  const U *stops=ice_layouts[layout];
  return n==stops[0] || n==stops[1] || n==stops[2] || n==stops[3];
}
static bool ice_rock(int x,int z) { return rink_stop(ice_layout(s.seed),x,z); }
static void slide_course(Mooring g,int layout) {
  for(int x=-11;x<=11;x++) for(int z=-11;z<=11;z++) {
    int ax=abs(x),az=abs(z);
    if (max(ax,az)==11) {
      mast(g,x,z,36,37,ICE);
      deck_tile(g,x,z,38,SNOW);
    } else if (ax%4==2 || az%4==2) deck_tile(g,x,z,35,QUAY);
  }
  for(int x=-8;x<=8;x+=4) for(int z=-8;z<=8;z+=4) {
    if (rink_stop(layout,x,z)) {
      for(int a=-1;a<=1;a++) for(int b=-1;b<=1;b++) {
        mast(g,x+a,z+b,36,37,JADE);
        deck_tile(g,x+a,z+b,38,SNOW);
      }
      deck_tile(g,x,z,39,LAMP);
    } else deck_tile(g,x,z,35,SNOW);
  }
}
// A growing tree maze. Every chamber belongs to the same connected
// component, with a two-block corridor even at a tight right angle.
static void canopy_maze(Mooring g,D key) {
  U seen[49]={0},path[49];
  int n=1;
  path[0]=45;
  seen[45]=1;
  for(int z=-11;z<=10;z++) for(int x=-11;x<=10;x++) {
    bool wall=(z+11)%3==0 || (x+11)%3==0;
    if (wall) {
      mast(g,x,z,36,38,LEAF);
      if (!((x+11)%3 || (z+11)%3)) {
        mast(g,x,z,36,39,LOG); deck_tile(g,x,z,40,LEAF);
      }
    } else deck_tile(g,x,z,35,x%3==0 && z%3==0 ? TILES : BOARD);
  }
  while(n) {
    int q=path[n-1],x=q%7,z=q/7;
    int choices[4],m=0;
    if (x && !seen[q-1]) choices[m++]=q-1;
    if (x<6 && !seen[q+1]) choices[m++]=q+1;
    if (z && !seen[q-7]) choices[m++]=q-7;
    if (z<6 && !seen[q+7]) choices[m++]=q+7;
    if (!m) { n--; continue; }
    key=hash(key+311);
    int to=q==45 && n==1 && !seen[38] ? 38 : choices[key%m];
    path[n++]=to; seen[to]=1;
    int a=x*3-9,b=z*3-9;
    for(int j=-1;j<=0;j++) {
      int u=to/7==z ? a+(to<q ? -2 : 1) : a+j;
      int v=to%7==x ? b+(to<q ? -2 : 1) : b+j;
      mast(g,u,v,36,38,AIR);
    }
  }
  // Spawn and exit terrace.
  for(int x=-2;x<=2;x++) mast(g,x,10,36,39,AIR);
  for(int j=0;j<3;j++) {
    Tile q=ports[JADE_HILLS].mark[j];
    mast(g,q.x+1,q.z+1,39,43,JADE);
    deck_tile(g,q.x+1,q.z+1,44,LAMP);
  }
}
static void ember_mill(Mooring g) {
  for(int j=0;j<3;j++) {
    Tile q=ports[CINDER_RIFT].mark[j];
    for(int z=-3;z<=3;z++) for(int x=-3;x<=3;x++) {
      int r=max(abs(x),abs(z));
      deck_tile(g,q.x+x,q.z+z,35,r==3 ? COPPER : r==2 ? VENT : BRICK);
    }
    for(int sign=-1;sign<=1;sign+=2) {
      int x=q.x+sign*3,z=q.z-3;
      mast(g,x,z,36,41,BRICK);
      deck_tile(g,x,z,37,VENT);
      deck_tile(g,x,z,42,COPPER);
      deck_tile(g,x,z,43,LAMP);
    }
    for(int x=-2;x<=2;x++) deck_tile(g,q.x+x,q.z-3,41,x%2 ? LAMP : CHAR);
  }
  for(int i=-2;i<=2;i++) {
    deck_tile(g,i,8-abs(i),35,COPPER);
    mast(g,i,0,36,37-abs(i)/2,BRICK);
  }
}
static void coral_pool(Mooring g) {
  for(int x=-13;x<=13;x++) for(int z=-13;z<=13;z++) {
    int l=abs(x)+abs(z),r=max(abs(x),abs(z));
    if(r==13 || l>=22) continue;
    if(abs(x)<=2 && z>=9) {
      mast(g,x,z,33,37,QUAY);
      deck_tile(g,x,z,38,x ? BOARD : TILES);
    }
    // Three sealed chambers with two-block-high gates at the floor.
    for(int j=0;j<3;j++) {
      Tile a=ports[REEF].mark[j];
      int dx=x-a.x,dz=z-a.z;
      if (max(abs(dx),abs(dz))!=4) continue;
      bool gate=j==1 ? (dz==4 && abs(dx)<=1) :
                 (dx==(j==0 ? 4 : -4) && abs(dz)<=1);
      mast(g,x,z,gate ? 35 : 33,41,j==1 ? JADE : ROSE);
      if(gate) deck_tile(g,x,z,35,LAMP);
      if((dx+dz)%4==0) mast(g,x,z,40,42,JADE);
    }
    if (z==-1 && abs(x)%4==2) {
      mast(g,x,z,33,35,ROSE);
      deck_tile(g,x,z,36,LAMP);
    }
  }
}
static void launch_port(Mooring g,D key,D seed) {
  shipyard(g);
  switch(g.theme) {
    case SAFFRON: loom(g); return;
    case FEN: garden_steps(g); break;
    case GLACIER: slide_course(g,ice_layout(seed)); break;
    case JADE_HILLS: canopy_maze(g,key); break;
    case CINDER_RIFT: ember_mill(g); break;
    case REEF: coral_pool(g); break;
  }
  for(int j=0;j<3;j++) {
    Tile q=ports[g.theme].mark[j];
    deck_tile(g,q.x,q.z,g.theme==REEF ? 32 : 35,SKY_PAD);
  }
}
// First verify all three locations. A requested upgrade only writes to
// the copy scratch buffer. A full sky or occupied pier leaves no half-port.
static bool raise_ports(State *t,U *data) {
  if (!t->far.layout || t->cloud.site[0]) return false;
  U places[SHORES]={0};
  Mob crew[SHORES]={0};
  for(int i=0;i<SHORES;i++) {
    for (int j=0;j<4;j++) {
      int site=(hash(t->seed+97*i)+j)%4+1;
      if (empty_sky(t,data,i,site)) { places[i]=site; break; }
    }
    if(!places[i]) return false;
    for(int u=2;u>=-2 && !crew[i].hp;u-=4) for(int d=16;d>=10;d--) {
      int x=shore_x(i,64+u,d),z=shore_z(i,64+u,d);
      if (data[sky_berth(x,15,z)]!=QUAY || data[sky_berth(x,16,z)] || data[sky_berth(x,17,z)]) continue;
      V q=v(x+.5f,16,z+.5f);
      bool free=true;
      for (int j=0;j<N;j++) if (dist(q,t->p[j].pos)<2) free=false;
      for (int j=0;j<M;j++) if (dist(q,t->crit[j].pos)<2) free=false;
      if (free) {
        crew[i]=(Mob){.pos=q,.kind=TRADER,.hp=3,.a=i ? (u>0 ? -PI*.5f : PI*.5f) : (u>0 ? 0 : PI)};
        break;
      }
    }
    if (!crew[i].hp) return false;
  }
  for(int i=0;i<SHORES;i++) {
    t->cloud.site[i]=places[i];
    t->cloud.guide[i]=crew[i];
    Mooring g={port_center(i,places[i]),coast_kind(t->far.layout,i),data};
    launch_port(g,hash(t->seed+7919*i),t->seed);
  }
  return true;
}
