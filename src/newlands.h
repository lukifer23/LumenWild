#pragma once
// Emberfall and Mirefen. Each has one landmark north of the east road,
// three cold beacons around it and a keeper who tends the place.
// All of it stays above Y11, clear of the Lantern Line below.
enum { WICKS=3 };
static const struct { U x,y,z; } wickAt[2][WICKS]={
  {{PEAK_X,38,PEAK_Z-8},{PEAK_X-16,15,PEAK_Z},{PEAK_X,33,PEAK_Z}},
  {{PEAK_X+4,33,PEAK_Z-3},{PEAK_X+11,12,PEAK_Z+5},{PEAK_X-16,18,PEAK_Z-1}}
};
static bool new_land(void) { return s.land.style>=EMBERFALL; }
static int wick_cell(int i) {
  const U *q=&wickAt[s.land.style-EMBERFALL][i].x;
  return idx(q[0],q[1],q[2]);
}
static int wick_at(int k) {
  if (new_land()) for (int i=0;i<WICKS;i++) if (wick_cell(i)==k) return i;
  return -1;
}
static bool wick_lit(int i) { return world[wick_cell(i)]==WICK_LIT; }
static int wicks_lit(void) {
  int n=0;
  if (new_land()) for (int i=0;i<WICKS;i++) n+=wick_lit(i);
  return n;
}
static V warden_spot(int style) {
  return style==EMBERFALL ? v(PEAK_X-2.5f,18,PEAK_Z-3.5f) : v(PEAK_X+.5f,16,PEAK_Z+.5f);
}
static int land_surface(int style,int x,int z,int h,D seed) {
  float a=field(x,z,9,seed+311);
  bool camp=max(abs(x-64),abs(z-64))<15;
  if (style==EMBERFALL) {
    float dx=x-PEAK_X,dz=z-PEAK_Z,r=hypotf(dx,dz);
    if (r<5.6f) return MAGMA;
    if (r<21) {
      // Three streams run off the cone, never down the southern approach.
      static const float way[]={-2.35f,-.62f,2.75f};
      if (r>9 && h>15) for (int i=0;i<LEN(way);i++) {
        float d=atan2f(dz,dx)-way[i]-.17f*sinf(r*.55f+i);
        if (d>PI) d-=2*PI;
        if (d<-PI) d+=2*PI;
        if (fabsf(d)*r<1.05f) return MAGMA;
      }
      return a>.47f ? CHAR : ASH;
    }
    if (h<=15) return SAND;
    if (!camp && a<.17f) return MAGMA;
    return h>=23 || a>.58f ? ASH : a<.23f ? CHAR : GRASS;
  }
  if (camp) return GRASS;
  return h<=14 ? (a<.4f ? SAND : PEAT) : h<=16 && a<.56f ? PEAT : GRASS;
}
static void marsh_plant(int x,int h,int z,D r) {
  if (h<=16 && r%4==1) put(x,h,z,REEDS);
  else if (r%173==2) put(x,h,z,GLOWCAP);
}
// A path of finished heights. Each column takes the nearest sample, so
// neighbours along a bend never differ by more than one step.
typedef struct { float gap[48][48]; U level[48][48]; } Ramp;
static void ramp_mark(Ramp *a,float x,float z,int h,float wide) {
  for (int v=fl(z-wide);v<=fl(z+wide);v++) for (int u=fl(x-wide);u<=fl(x+wide);u++) {
    int i=u-(PEAK_X-24),j=v+6;
    float d=hypotf(u+.5f-x,v+.5f-z);
    if ((unsigned)i>=48 || (unsigned)j>=48 || d>wide || (a->level[j][i] && a->gap[j][i]<=d)) continue;
    a->gap[j][i]=d;a->level[j][i]=h;
  }
}
static void clear_column(HomeSite *t,int x,int y,int z,int high) {
  for (int j=0;j<high;j++) home_put(t,x,y+j,z,AIR);
}
// A lamp-lit road leaves the east village street and heads north.
static void land_road(HomeSite *t,int end,int goal) {
  int x=PEAK_X+2,h=18;
  for (int z=62;z>=end;z--) {
    int left=z-end;
    int want=max(goal-left,min(goal+left,max(16,t->height[x+z*HOME_SIDE])));
    h+=(want>h)-(want<h);
    pave(t,x,z,h,1,0);
    if (z%7==3) {
      home_put(t,x+1,h,z,LOG);
      home_put(t,x+1,h+1,z,t->state->land.style==EMBERFALL ? EMBERSTONE : LAMP);
    }
  }
}
static void fire_mountain(HomeSite *t) {
  const int cx=PEAK_X,cz=PEAK_Z;
  land_road(t,37,18);
  // The climb circles the cone one and a quarter times to its rim.
  static Ramp ramp;
  memset(&ramp,0,sizeof ramp);
  for (int i=0;i<=900;i++) {
    float u=i/900.f,a=1.13f-u*7.9f,r=19.5f-11.3f*u;
    ramp_mark(&ramp,cx+.5f+r*cosf(a),cz+.5f+r*sinf(a),18+(int)(20*u+.5f),1.7f);
  }
  for (int j=0;j<48;j++) for (int i=0;i<48;i++) {
    int h=ramp.level[j][i],x=i+cx-24,z=j-6;
    if (!h || z<1) continue;
    clear_column(t,x,h,z,5);
    for (int y=h-1;y>=h-4;y--) home_put(t,x,y,z,y==h-1 && ramp.gap[j][i]<.8f ? BLOCK : CHAR);
  }
  // Join the foot of the climb to the end of the road.
  for (int x=cx+1;x<=cx+9;x++) for (int z=35;z<=37;z++) {
    clear_column(t,x,18,z,5);
    home_put(t,x,17,z,z==36 ? BLOCK : CHAR);
    home_put(t,x,16,z,CHAR);
  }
  // Rim lights mark the last turn from below.
  for (int i=0;i<6;i++) {
    int x=cx+(int)roundf(9*cosf(i*PI/3+.5f)),z=cz+(int)roundf(9*sinf(i*PI/3+.5f));
    if (t->blocks[home_cell(x,37,z)]!=AIR) home_put(t,x,38,z,EMBERSTONE);
  }
  // The forge hall lies under a solid floor below the crater lake.
  for (int z=-8;z<=8;z++) for (int x=-8;x<=8;x++) {
    int d=x*x+z*z;
    if (d>66) continue;
    int roof=26-d/16;
    home_put(t,cx+x,16,cz+z,CHAR);
    bool moat=d>=37 && d<=50 && abs(x)>1 && !(x>=5 && abs(z)<=2) && !(x<=-5 && abs(z)<=1);
    home_put(t,cx+x,17,cz+z,moat ? MAGMA : d<=5 ? TILES : (x+z)&1 ? BLOCK : CHAR);
    clear_column(t,cx+x,18,cz+z,roof-18);
    for (int y=roof;y<29;y++) home_put(t,cx+x,y,cz+z,CHAR);
    if (d<=31) for (int y=29;y<32;y++) home_put(t,cx+x,y,cz+z,MAGMA);
  }
  for (int z=cz+7;z<=37;z++) for (int x=-2;x<=3;x++) {
    bool wall=x==-2 || x==3;
    // The road arrives two columns to the east of the hall's axis.
    if (wall && z<35) for (int y=18;y<22;y++) home_put(t,cx+x,y,z,z%4==1 && y==20 ? EMBERSTONE : CHAR);
    if (wall) continue;
    home_put(t,cx+x,16,z,CHAR);
    home_put(t,cx+x,17,z,x==0 || x==1 ? TILES : BLOCK);
    clear_column(t,cx+x,18,z,4);
    if (z<35) home_put(t,cx+x,22,z,BRICK);
  }
  // Portal columns and lintel.
  for (int x=-2;x<=3;x+=5) for (int y=18;y<24;y++) home_put(t,cx+x,y,35,y==21 ? EMBERSTONE : BRICK);
  for (int x=-2;x<=3;x++) home_put(t,cx+x,23,35,BRICK);
  // The great furnace, its bellows pipes and the smith's anvil.
  for (int x=-3;x<=3;x++) for (int y=18;y<=23;y++) {
    bool mouth=abs(x)<=1 && y>=19 && y<=21;
    home_put(t,cx+x,y,cz-7,mouth ? MAGMA : abs(x)==3 ? COPPER : BRICK);
    if (abs(x)==2 || y==18 || y==22) home_put(t,cx+x,y,cz-6,y==22 ? COPPER : BRICK);
  }
  home_put(t,cx,18,cz-2,CHAR);
  home_put(t,cx,19,cz-2,COPPER);
  for (int a=-1;a<=1;a+=2) {
    for (int y=18;y<23;y++) { home_put(t,cx+5*a,y,cz+4,CHAR);home_put(t,cx+5*a,y,cz-4,CHAR); }
    home_put(t,cx+5*a,20,cz+4,EMBERSTONE);
    home_put(t,cx+5*a,20,cz-4,EMBERSTONE);
  }
  // Nine steam vents under a chimney. Their draught lifts a climber
  // from the hall floor to the rim while the mountain breathes out.
  for (int x=cx+6;x<=cx+8;x++) for (int z=cz-1;z<=cz+1;z++) {
    home_put(t,x,17,z,FUMAROLE);
    clear_column(t,x,18,z,26);
  }
  // West tube. Basalt steps cross the molten floor to the second beacon.
  for (int x=cx-17;x<=cx-7;x++) for (int z=cz-2;z<=cz+2;z++) {
    int dz=abs(z-cz),d=cx-7-x,floor=max(15,18-d);
    home_put(t,x,floor-2,z,CHAR);
    bool wall=dz==2 || x==cx-17;
    for (int y=floor-1;y<=floor+4;y++) home_put(t,x,y,z,wall || y==floor+4 ? CHAR : AIR);
    if (!wall) home_put(t,x,floor-1,z,d>3 && d<9 && (d%2==0 || dz) ? MAGMA : CHAR);
  }
  home_put(t,cx-13,17,cz-2,EMBERSTONE);
  home_put(t,cx-10,18,cz+2,EMBERSTONE);
  // A ladder drops inside the rim. Two jumps reach the lake's pillar.
  for (int y=32;y<38;y++) { home_put(t,cx,y,cz+6,CHAR);home_put(t,cx,y,cz+5,STEPS); }
  clear_column(t,cx,38,cz+6,3);
  home_put(t,cx,37,cz+6,BLOCK);
  home_put(t,cx,31,cz+5,CHAR);
  home_put(t,cx,31,cz+4,CHAR);
  home_put(t,cx,31,cz+2,BLOCK);
  for (int x=-1;x<=1;x++) for (int z=-1;z<=0;z++) home_put(t,cx+x,31,cz+z,BLOCK);
  home_put(t,cx,32,cz,BLOCK);
  clear_column(t,cx,38,cz-8,3);
  home_put(t,cx,37,cz-8,BLOCK);
}
static void leaf_ball(HomeSite *t,int x,int y,int z,int r) {
  for (int a=-r;a<=r;a++) for (int b=-r;b<=r;b++) for (int c=-1;c<=1;c++) {
    if (a*a+b*b+3*c*c>r*r+1 || (unsigned)(x+a)>=HOME_SIDE || (unsigned)(z+b)>=HOME_SIDE) continue;
    if (t->blocks[home_cell(x+a,y+c,z+b)]==AIR) home_put(t,x+a,y+c,z+b,LEAF);
  }
}
static void hollow_oak(HomeSite *t) {
  const int cx=PEAK_X,cz=PEAK_Z;
  land_road(t,37,16);
  // The boardwalk bends across the mere between leaning posts.
  for (int z=36;z>=cz+4;z--) {
    int mid=z<cz+7 ? cx : cx+(z>29)+(int)roundf(3.1f*sinf((36-z)*PI/12.f));
    for (int x=mid-1;x<=mid+1;x++) {
      home_put(t,x,15,z,BOARD);
      clear_column(t,x,16,z,4);
      if (z%4==0 && x!=mid) for (int y=14;y>=11;y--) home_put(t,x,y,z,LOG);
    }
    if (z%5==1) {
      home_put(t,mid+2,15,z,LOG);home_put(t,mid+2,16,z,LOG);home_put(t,mid+2,17,z,GLOWCAP);
    }
  }
  // A dead oak, hollow to the crown, with roots splayed into the water.
  for (int z=-6;z<=6;z++) for (int x=-6;x<=6;x++) {
    int d=x*x+z*z;
    bool inner=abs(x)<=2 && abs(z)<=2;
    if (d<=20) for (int y=11;y<=32;y++)
      home_put(t,cx+x,y,cz+z,!inner || y<15 ? LOG : y==15 ? BOARD : AIR);
    else if (d<=37 && noise(x+40,z+40,t->state->seed)%3) for (int y=11;y<=14+(d<28);y++)
      if (abs(x)>2 || z<0) home_put(t,cx+x,y,cz+z,LOG);
  }
  for (int z=cz+3;z<=cz+4;z++) for (int x=cx-1;x<=cx+1;x++) {
    home_put(t,x,15,z,BOARD);
    clear_column(t,x,16,z,4-(x!=cx));
  }
  // Sixteen steps make one turn around the keeper's floor.
  static const signed char turn[16][2]={{0,2},{1,2},{2,2},{2,1},{2,0},{2,-1},{2,-2},{1,-2},{0,-2},
    {-1,-2},{-2,-2},{-2,-1},{-2,0},{-2,1},{-2,2},{-1,2}};
  for (int x=-5;x<=5;x++) for (int z=-5;z<=5;z++) if (x*x+z*z<=30) {
    home_put(t,cx+x,32,cz+z,BOARD);
    clear_column(t,cx+x,33,cz+z,4);
  }
  for (int i=1;i<=16;i++) {
    int x=cx+turn[i%16][0],z=cz+turn[i%16][1];
    home_put(t,x,15+i,z,i%4 ? BOARD : LOG);
    clear_column(t,x,16+i,z,17-i);
  }
  for (int i=3;i<16;i+=4) home_put(t,cx+turn[i][0]*3/2,17+i,cz+turn[i][1]*3/2,GLOWCAP);
  // Broken limbs carry the last leaves, with lights hung beneath.
  for (int i=0;i<7;i++) {
    float a=i*.898f+.35f;
    int base=25+(i*5)%7,reach=8+i%3;
    for (int j=4;j<=reach;j++)
      home_put(t,cx+(int)roundf(j*cosf(a)),base+(j-3)/2,cz+(int)roundf(j*sinf(a)),LOG);
    int x=cx+(int)roundf(reach*cosf(a)),z=cz+(int)roundf(reach*sinf(a)),y=base+(reach-3)/2;
    leaf_ball(t,x,y+1,z,3);
    for (int j=1;j<=2+i%2;j++) if (t->blocks[home_cell(x,y-j,z)]==AIR)
      home_put(t,x,y-j,z,j==2+i%2 ? GLOWCAP : LEAF);
  }
  for (int i=0;i<4;i++) {
    int x=cx+(i&1 ? 4 : -4),z=cz+(i&2 ? 3 : -4);
    for (int y=33;y<36+i%2;y++) home_put(t,x,y,z,LOG);
    leaf_ball(t,x,36+i%2,z,2);
  }
  // A drowned crypt. Its only opening faces the boardwalk.
  int ax=wickAt[1][1].x,az=wickAt[1][1].z;
  for (int x=-2;x<=2;x++) for (int z=-2;z<=2;z++) {
    bool wall=abs(x)==2 || abs(z)==2,gap=x==-2 && abs(z)<=1;
    home_put(t,ax+x,11,az+z,BLOCK);
    for (int y=12;y<=14;y++) home_put(t,ax+x,y,az+z,wall && !(gap && y<14) ? y==13 ? TILES : BLOCK : SEA);
    home_put(t,ax+x,15,az+z,wall ? BLOCK : TILES);
  }
  home_put(t,ax,16,az,GLOWCAP);
  home_put(t,ax+1,12,az+1,GLOWCAP);
  // Stumps stand one jump apart on the way to the western hummock.
  int wx=wickAt[1][2].x,wz=wickAt[1][2].z;
  for (int i=0;i<4;i++) {
    int x=cx-4-i*3,z=cz+5-i;
    for (int a=0;a<2;a++) for (int b=0;b<2;b++) for (int y=11;y<=15;y++)
      home_put(t,x-a,y,z-b,LOG);
  }
  for (int x=cx-4;x<=cx-1;x++) { home_put(t,x,15,cz+5,BOARD);clear_column(t,x,16,cz+5,3); }
  for (int x=-3;x<=3;x++) for (int z=-3;z<=3;z++) {
    int d=x*x+z*z,top=d<3 ? 17 : d<6 ? 16 : 15;
    if (d>11) continue;
    for (int y=11;y<=top;y++) home_put(t,wx+x,y,wz+z,y==top ? d<3 ? BLOCK : GRASS : PEAT);
    clear_column(t,wx+x,top+1,wz+z,5);
  }
  home_put(t,wx-2,17,wz-1,GLOWCAP);
}
static void raise_landmark(HomeSite *t,int style) {
  if (style==EMBERFALL) fire_mountain(t);
  else hollow_oak(t);
  for (int i=0;i<WICKS;i++) {
    int x=wickAt[style-EMBERFALL][i].x,y=wickAt[style-EMBERFALL][i].y,z=wickAt[style-EMBERFALL][i].z;
    home_put(t,x,y,z,WICK);
  }
}
