#pragma once
#include "postink.h"
// Two ordinary board faces share one tile. Looking from any side gives
// the same lettering, clipped and shaded by the exact terrain hit.
enum { CLOTH_W=48, CLOTH_H=2*CLOTH_W };
typedef struct { D texel[CLOTH_H][CLOTH_W]; } Cloth;
static void stitch_word(Cloth *tile,int y,const char *word,int n,D color) {
  prepare_font();
  for(int i=0;i<n;i++) {
    const Glyph *g=typeMap[(U)word[i]];
    if(!g) continue;
    int x=(CLOTH_W+1-6*n)/2+i*6;
    for(int j=0;j<g->count;j++)
      tile->texel[y+g->dots[j].y][x+g->dots[j].x]=color;
  }
}
static void weave_post(Cloth *tile,const TrailPost *m) {
  D hue=postHue[m->color],cloth=postDye[m->color];
  memset(tile,0,sizeof *tile);
  for(int y=2;y<CLOTH_H;y++) for(int x=0;x<CLOTH_W;x++) {
    int side=min(x,47-x),edge=92-abs(x-23)/2;
    if(y>edge || (side<4 && (y<40 || y>62) && y>6)) continue;
    D c=lit(cloth,((x/5)&1 ? 244 : 271)+((x+y)&1)*6);
    if(side==4 || y==edge) c=INK;
    if(side==6 || y==edge-2) c=hue;
    if(y<=6) c=y==2 || y==6 ? 0x622e21 : side<4 ? WHITE : y==3 ? GOLD : 0xcf823e;
    if(y>=40 && y<=62) c=y==40 || y==62 ? GOLD :
      y==41 || y==61 ? 0x502e30 : y==51 ? 0x1b192b : 0x101729;
    if(y>=8 && y<=38 && abs(2*x-47)+abs(2*y-46)<34) c=mix(c,INK,68);
    tile->texel[y][x]=c;
  }
  for(int pass=1;pass>=0;pass--) for(int y=0;y<27;y++) for(int x=0;x<27;x++)
    if(postStitch[m->sign][y/3]&(1u<<(x/3)))
      tile->texel[10+y+2*pass][11+x+pass]=pass ? INK : y<11 ? WHITE : mix(hue,WHITE,122);
  int n=strlen(m->name),split=min(8,n),last=split;
  if(n>8) {
    for(int i=8;i>=n-9 && i>0;i--) if(m->name[i]==' ') { split=i; last=i+1;break; }
  }
  stitch_word(tile,n>8 ? 43 : 48,m->name,split,WHITE);
  if(n>8) stitch_word(tile,53,m->name+last,n-last,WHITE);
  int a=m->arrow;
  const char *way=postWay[a];
  stitch_word(tile,66,way,strlen(way),WHITE);
  for(int i=-5;i<=5;i++) for(int j=-5;j<=5;j++) {
    int l=a&1 ? i : j;
    int u=a==1 ? -j : a==2 ? i : a==3 ? j : -i;
    if(a ? (abs(l)<=1 && u>=-4) || (u>=0 && abs(l)<=5-u && abs(l)>=3-u) :
           abs(i)+abs(j)<=5 && abs(i)+abs(j)>=2)
      tile->texel[80+j][23+i]=GOLD;
  }
}
typedef struct { int cell,top,next; } PostLayer;
static struct {
  TrailPost keys[POSTS];
  Cloth cloth[POSTS];
  PostLayer face[2*POSTS+1];
  U heads[256];
  int count,pleat[POSTS];
} flags;
static unsigned cell_bucket(int k) { return ((D)k*2654435769u)>>24; }
static void prepare_posts(void) {
  // The two row workers read this immutable lookup during tracing.
  // Renaming a post does not invalidate the depth or the sky cache.
  if(memcmp(flags.keys,s.posts,sizeof flags.keys)) {
    memset(flags.heads,0,sizeof flags.heads);
    flags.count=0;
    for(int j=0;j<POSTS;j++) {
      TrailPost *m=s.posts+j;
      if(!m->base) continue;
      if(memcmp(m,flags.keys+j,sizeof *m)) weave_post(flags.cloth+j,m);
      int k=picture_cell(m->base&255,m->base>>16,(m->base>>8)&255);
      for(int t=0;t<2;t++,k+=LAYER_STRIDE) {
        unsigned h=cell_bucket(k);
        int f=1+j*2+t;
        flags.face[f]=(PostLayer){k,t,flags.heads[h]};
        flags.heads[h]=f;
      }
      flags.count++;
    }
    memcpy(flags.keys,s.posts,sizeof flags.keys);
  }
  if(flags.count) {
    static const int ripple[8]={0,1,1,0,0,-1,-1,0};
    for(int j=0;j<POSTS;j++) flags.pleat[j]=ripple[(s.tick/5+3*j)&7];
  }
}
static int __attribute__((noinline)) post_face(int k) {
  for(int n=flags.heads[cell_bucket(k)];n;n=flags.face[n].next)
    if(flags.face[n].cell==k) return n;
  return 0;
}
static inline D sign_pattern(int id,float u,float v,D fallback) {
  int x=(int)(u*CLOTH_W),y=CLOTH_H-1-(int)(v*CLOTH_W);
  if(y>71) x+=flags.pleat[id];
  if((unsigned)x>=CLOTH_W || (unsigned)y>=CLOTH_H) return fallback;
  D c=flags.cloth[id].texel[y][x];
  return c ? c : fallback;
}
static V postRay[4];
// At two metres the standard terrain samples can skip a complete row
// of lettering. For nearby fabric, intersect the three other pixels in
// that 2x2 footprint with the same face. Never cross a voxel boundary
// or alter the terrain depth. Only the ink needs full resolution.
static bool __attribute__((noinline)) sign_paint(int face,Hit a,V pt,V d,
        D *column,int i,int j,bool full,bool wet,int light,D horizon,int fog) {
  int id=(face-1)/2;
  float normal=a.side==0 ? d.x : d.z;
  float across=a.side==0 ? pt.z : pt.x;
  float u=across-fl(across),y=pt.y-fl(pt.y);
  bool reverse=a.side==0 ? d.x<0 : d.z>0;
  int row=flags.face[face].top;
  D ground=*column;
  D ink=sign_pattern(id,reverse ? 1-u : u,y+row,ground);
  if(full || wet || a.t<.8f || a.t>5.5f || fabsf(normal)<.15f) {
    *column=wet && ink!=ground ? mix(ink,0x24bcbe,40) : ink;
    return false;
  }
  for(int n=0;n<4;n++) {
    D c=ink;
    if(n) {
      V delta=postRay[n];
      V next=add(d,delta);
      float dt=-a.t*(a.side==0 ? delta.x/next.x : delta.z/next.z);
      V step=add(mul(next,dt),mul(delta,a.t));
      float x=u+(a.side==0 ? step.z : step.x),h=y+step.y;
      if(x>=0 && x<1 && h>=0 && h<1)
        c=sign_pattern(id,reverse ? 1-x : x,h+row,ground);
    }
    pixels[j+(n>>1)][i+(n&1)]=mix(lit(c,light),horizon,fog);
    depth[j+(n>>1)][i+(n&1)]=a.t;
  }
  return true;
}
