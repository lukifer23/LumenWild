#pragma once
// New fittings sit on existing supports. Never place an invisible
// obstacle on a road or put geometry through a player's reconstruction.
static bool town_in_view(Lens l,V q,float radius) {
  V d=add(q,mul(l.eye,-1));
  float z=dot(l.forward,d);
  return z>-radius && z<farclip && fabsf(dot(l.right,d))<view_span(z)*.83f+radius &&
         fabsf(dot(l.up,d))<view_span(z)*.62f+radius;
}
// Close fittings use the same samples as the block faces beneath them.
// Keep distant stitching and small window details at full resolution.
// Change just this model's Lens. The rest of the scene (and Field Lens
// tags) must be independent of which fittings were visible.
static Lens fitting_lens(Lens l,V center) {
  static const Slice close={0,SH,2,false};
  if(!hd && !l.slice && dist(l.eye,center)<4.75f) l.slice=&close;
  return l;
}
static void wind_wheel(Lens l,Joint pin,int town,bool turning,float t) {
  if (turning) {
    // The two farms turn in opposite directions. One turn per
    // eight seconds, with the same small gust on host and guest.
    float phase=(town ? -1 : 1)*(t*(2*PI/240)+.24f*sinf(t*(2*PI/540)));
    D cloth=town ? 0xfc5375 : 0x159b92;
    D trim=town ? 0x8c3261 : 0x136381;
    bool near=dist(l.eye,pin.pos)<15;
    for (int i=0;i<4;i++) {
      Joint blade=bank(pin,phase+.48f+i*PI*.5f);
      cube(l,blade,0,.74f,.064f,.093f,1.28f,.096f,0x733636);
      cube(l,blade,.171f,.82f,.08f,.344f,.90f,.058f,0xffefa4);
      cube(l,blade,.171f,1.165f,.098f,.365f,.232f,.082f,cloth);
      if (!near) continue;
      cube(l,blade,.335f,.82f,.121f,.041f,.94f,.03f,trim);
      for(int j=0;j<3;j++)
        cube(l,blade,.165f,.414f+j*.29f,.13f,.36f,.043f,.025f,0xd79546);
      cube(l,blade,.166f,1.27f,.135f,.37f,.046f,.028f,GOLD);
    }
  }
  Joint wheel=bank(pin,.7854f);
  cube(l,wheel,0,0,.148f,.443f,.443f,.157f,0x582941);
  cube(l,wheel,0,0,.245f,.335f,.335f,.064f,turning ? GOLD : 0xa8714e);
  cube(l,pin,0,0,.273f,.172f,.172f,.071f,turning ? TEAL : INK);
  if(turning) cube(l,pin,.035f,.032f,.314f,.043f,.042f,.022f,WHITE);
}
static void draw_pump(Lens l,int town,float t) {
  int x=lane_x(6+2*town);
  V p=v(x+.5f,21.73f,63.11f);
  if (!town_in_view(l,p,1.6f) || !mill_mount(town)) return;
  l=fitting_lens(l,p);
  Joint pin=upright(p,PI);
  if (at(x,22,63)!=AIR || at(x,21,63)!=AIR) return;
  cube(l,pin,0,.29f,-.065f,.31f,1.18f,.14f,0x5e3040);
  cube(l,pin,0,.69f,.022f,.39f,.12f,.081f,GOLD);
  bool turning=mill_turns(town);
  wind_wheel(l,pin,town,turning,t);
}
static void draw_bakery(Lens l,int town,float t) {
  int x=lane_x(7+2*town);
  V p=v(x+.5f,20.31f,62.02f);
  if (!town_in_view(l,p,2.2f) || !bakery_windows(town)) return;
  D stripe=town ? 0xff5776 : 0x13b8ae;
  D shade=town ? 0xb13c5c : 0x147182;
  l=fitting_lens(l,p);
  Joint wall=upright(p,PI);
  if (dist(l.eye,p)<15) for(int i=-1;i<=1;i+=2) {
    if (at(x+i,19,62)!=AIR) continue;
    Joint glass=pivot(wall,i,-.81f,0,0);
    for(int j=-1;j<=1;j+=2) {
      cube(l,glass,0,.399f*j,0,.90f,.095f,.06f,shade);
      cube(l,glass,.414f*j,0,0,.064f,.762f,.053f,stripe);
    }
    Joint star=bank(glass,PI*.25f);
    for(int j=-1;j<=1;j+=2) {
      cube(l,star,.18f*j,0,.027f,.051f,.40f,.044f,GOLD);
      cube(l,star,0,.18f*j,.027f,.40f,.051f,.044f,GOLD);
    }
    cube(l,star,0,0,.032f,.182f,.182f,.066f,stripe);
    float u=sinf((t+i*90)*PI/90.f);
    if (u>.61f) cube(l,star,0,0,.07f,.122f*u,.122f*u,.03f,WHITE);
  }
  if (at(x,20,61)!=LAMP) return;
  for(int i=-1;i<=1;i++) if(at(x+i,20,62)!=AIR) return;
  // Keep the canopy above both top door blocks. Its hem flexes
  // in the breeze without touching the walking plane below.
  Joint beam=pivot(wall,0,.47f,.015f,-.42f);
  for(int i=-3;i<=3;i++) {
    float dx=i*.417f;
    float flutter=.044f*sinf((t+i*6)*PI/45);
    cube(l,beam,dx,0,.47f,.425f,.095f,.95f,i%2 ? stripe : 0xffe9b1);
    cube(l,wall,dx,.002f+flutter*.5f,.873f,.411f,.20f-flutter,.094f,i%2 ? shade : 0xffb958);
    cube(l,wall,dx,-.10f+flutter,.873f,.328f,.065f,.081f,i%2 ? stripe : 0xffdd9d);
  }
  cube(l,wall,0,.123f,.904f,2.954f,.066f,.083f,GOLD);
  // A loaf on a brass-rimmed sign in the gable.
  if (at(x,22,62)==(town ? TILES : BRICK) && at(x,22,63)==AIR && at(x,21,63)==AIR) {
    Joint sign=upright(v(x+.5f,22.08f,63.082f),PI);
    cube(l,sign,0,0,0,.91f,.69f,.174f,shade);
    cube(l,sign,0,0,.082f,.823f,.605f,.102f,0x502d47);
    cube(l,sign,0,-.041f,.159f,.68f,.202f,.12f,0xdb6930);
    cube(l,sign,0,.059f,.168f,.56f,.165f,.132f,GOLD);
    for(int i=-1;i<=1;i++) cube(l,sign,.165f*i,.10f,.238f,.063f,.128f,.023f,0xffedbb);
  }
}


// Search only on a new cell, world edit or rank. A dense farm has
// bounded drawing cost. Nearest beds and kitchens get the animation.
enum { NEAR_STOVES=10, NEAR_WATER=10, NEAR_HOMES=6, YARD_RADIUS=8 };
typedef struct { int cell,face; } Mount;
static struct {
  D revision;
  int cell,width,rank,homes;
  Mount mount[NEAR_HOMES];
  int ovens[NEAR_STOVES],waters[NEAR_WATER],stoves,sprays;
} yards;
static void find_yards(V eye) {
  int cx=fl(eye.x),cy=fl(eye.y),cz=fl(eye.z);
  int rank=s.trust[0]+5*s.trust[1]+(s.mode==2 ? 25 : 0)+50*s.favors;
  int cell=idx(cx,cy,cz);
  if (yards.cell==cell && yards.revision==terrainRevision && yards.width==W && yards.rank==rank) return;
  yards.cell=cell; yards.revision=terrainRevision; yards.width=W; yards.rank=rank;
  yards.stoves=yards.sprays=yards.homes=0;
  for(int r=0;r<=YARD_RADIUS;r++) for(int dz=-r;dz<=r;dz++) {
    int z=cz+dz;
    if ((unsigned)z>=(unsigned)W) continue;
    for(int dx=-r;dx<=r;dx+=abs(dz)==r ? 1 : 2*r) {
      int x=cx+dx;
      if ((unsigned)x>=(unsigned)W) continue;
      for (int y=min(H-2,cy+2);y>=max(1,cy-5);y--) {
        int k=idx(x,y,z);
        int a=world[k];
        if (!a) continue;
        int face=-1;
        if (a==SEA) {
          if (!rank || world[k+W*W]!=AIR) continue;
          if (yards.sprays<NEAR_WATER && pumped_water(x,y,z)) yards.waters[yards.sprays++]=k;
          if (yards.homes<NEAR_HOMES && gift_known(BERRY_BUN)) face=mill_facing(x,y,z);
        } else if (oven(a)) {
          if (yards.stoves<NEAR_STOVES && world[k+W*W]==AIR && (a!=OVEN || pie_yield(k)>2))
            yards.ovens[yards.stoves++]=k;
        } else if (yards.homes<NEAR_HOMES) {
          if (a==CHEST) face=shop_facing(x,y,z);
          else if (a==MUSIC_ON) face=stage_facing(x,y,z);
        }
        if (face>=0) yards.mount[yards.homes++]=(Mount){k,face};
      }
    }
  }
}
#include "porch.h"
static void oven_tray(Lens l,int k,float beat) {
  int x=k%W,y=k/(W*W)+1,z=k/W%W;
  V p=v(x+.5f,y+.014f,z+.5f);
  if (!town_in_view(l,p,.92f) || occupied_by(x,y,z)) return;
  l=fitting_lens(l,p);
  int a=world[k],count=pie_yield(k);
  Joint base=upright(p,0);
  if (count==3) {
    cube(l,base,0,.018f,0,.946f,.045f,.946f,0x2e7184);
    cube(l,base,0,.036f,0,.875f,.033f,.875f,0x49d9cc);
    cube(l,base,0,.052f,0,.743f,.032f,.743f,0x462743);
  }
  if (a==OVEN) return;
  if (a==READY) {
    if (count==2) cube(l,base,0,.036f,0,.81f,.068f,.51f,0x463141);
    for (int i=0;i<count;i++) {
      float dx=i==2 ? 0 : i ? .19f : -.19f;
      float dz=count==2 ? 0 : i==2 ? .177f : -.151f;
      Joint pie=pivot(base,dx,.123f,dz,0);
      cube(l,pie,0,0,0,.29f,.095f,.256f,0xc8622a);
      cube(l,pie,0,.052f,0,.322f,.061f,.287f,GOLD);
      cube(l,pie,0,.102f,0,.23f,.069f,.207f,0xffd275);
      cube(l,pie,0,.141f,0,.074f,.02f,.064f,0xe84646);
    }
  }
  for(int j=0;j<3;j++) {
    float u=fmodf(beat+k%41+16*j+48,48)*(.020833333f);
    float phase=2*PI*u+j*1.93f;
    float r=.137f*sinf(u*PI);
    D c=a==READY || u>.6f ? 0xfff3cd : a==BAKING ? 0xff8334 : GOLD;
    Joint puff=bank(pivot(base,.207f*sinf(phase),.28f+u*.63f,.158f*cosf(phase),0),phase);
    cube(l,puff,0,0,0,r,r,r,c);
    cube(l,puff,r*.58f,r*.36f,0,r*.68f,r*.64f,r*.7f,WHITE);
  }
}
static void kitchen_scene(Lens l,float beat) {
  find_yards(l.eye);
  for(int i=0;i<yards.homes;i++) yard_fitting(l,yards.mount[i],beat);
  for(int i=0;i<yards.stoves;i++) oven_tray(l,yards.ovens[i],beat);
  for(int i=0;i<yards.sprays;i++) {
    int k=yards.waters[i];
    V p=v(k%W+.5f,k/(W*W)+1.014f,k/W%W+.5f);
    if (!town_in_view(l,p,.79f) || dist(l.eye,p)<.57f) continue;
    Joint q=upright(p,0);
    for(int j=0;j<3;j++) {
      float u=fmodf(beat+k%33+12*j+36,36)/36;
      float height=u*(1-u)*1.86f;
      float r=(j==1 ? .095f : .066f)*(1-u*.6f);
      float x=(j-1)*.23f+u*.11f;
      cube(l,q,x,height,.36f-u*.72f,r,r*1.5f,r,j==1 ? WHITE : 0x61fffc);
    }
  }
}
static void town_scene(Player *cam) {
  Lens l=lens(cam);
  float beat=(s.tick%4320)+poseFraction-1;
  if (!racing && !training && !riding(me)) kitchen_scene(l,beat);
  for(int town=0;town<2;town++) {
    V square=v(village_x(6+2*town)+.5f,20,64);
    if (!s.trust[town] || !town_in_view(l,square,10)) continue;
    draw_pump(l,town,beat);
    draw_bakery(l,town,beat);
    bunting(l,town,beat);
  }
}
