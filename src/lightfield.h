#pragma once
// Lamps are fixed at block centers. At an integer corner the squared
// distance is .75 plus the sum of three terms n*(n+1). Keep those sums
// in bytes. Even the dimmest surface is out of range before the cutoff.
// One extra strip on each axis includes the far faces of the last cells.
enum { LAMP_W=WIDE_SIDE/8+1, LAMP_H=H/8+1, DARK_CORNER=48 };
typedef U LightRow __attribute__((vector_size(8)));
static LightRow lampCorners[LAMP_H*8][LAMP_W*8][LAMP_W];
// Each byte locates the emitters of eight consecutive blocks. Padding
// lets an eight-corner run include lights in either neighboring group.
static U lampBits[H][WIDE_SIDE][LAMP_W+2];
static U lampDirty[LAMP_H][LAMP_W][LAMP_W];
static int lampGroups;
static void clear_lamps(void) {
  memset(lampBits,0,sizeof lampBits);
  memset(lampDirty,0,sizeof lampDirty);
  memset(lampCorners,DARK_CORNER,sizeof lampCorners);
  lampGroups=0;
}
static void index_lamps(const U *blocks,int y,int z) {
  for(int n=0;n<W/8;n++) {
    int mask=0;
    for(int i=0;i<8;i++) if(optics[blocks[8*n+i]]&LIGHT_SOURCE) mask|=1<<i;
    U *group=&lampBits[y][z][n+1];
    if(mask==*group) continue;
    lampGroups+=!!mask-!!*group;
    *group=mask;
    // Within seven blocks a change can reach at most the adjacent
    // tile on either side. The extra edge tile is part of the field.
    for(int ty=max(0,y-6)/8;ty<=min(H,y+7)/8;ty++)
      for(int tz=max(0,z-6)/8;tz<=min(W,z+7)/8;tz++)
        for(int tx=max(0,n-1);tx<=n+1;tx++) lampDirty[ty][tz][tx]=1;
  }
}
static inline LightRow nearer_row(LightRow a,LightRow b) {
  LightRow use=(LightRow)(a<b);
  return (a&use)|(b&~use);
}
// Collapse the nearest light to the left or right of each corner. The
// sentinel bit seven positions away handles an empty half without clz(0).
static LightRow lamp_profile(unsigned bits) {
  LightRow out;
  for(int k=0;k<8;k++,bits>>=1) {
    int lo=__builtin_clz((bits<<24)|(1u<<24));
    int hi=__builtin_ctz((bits>>8)|128u);
    int a=min(hi,lo);
    out[k]=a*(a+1);
  }
  return out;
}
static void light_tile(int tx,int ty,int tz) {
  int y=8*ty,z=8*tz;
  LightRow block[8][8];
  memset(block,DARK_CORNER,sizeof block);
  // Project the nearest distance in X, then Z, then Y. Dense glass
  // walls and player-built lamp mosaics have the same bounded cost.
  for(int sy=max(y-7,0);sy<min(y+14,H);sy++) {
    LightRow stripe[8];
    bool used=false;
    for(int sz=max(z-7,0);sz<min(z+14,W);sz++) {
      U *p=lampBits[sy][sz]+tx;
      unsigned bits=p[0]|(p[1]<<8)|(p[2]<<16);
      if(!bits) continue;
      if(!used) { memset(stripe,DARK_CORNER,sizeof stripe);used=true; }
      LightRow dx=lamp_profile(bits);
      for(int k=0;k<8;k++) {
        int d=sz-z-k;
        if(d< -7 || d>6) continue;
        stripe[k]=nearer_row(stripe[k],dx+(U)(d*(d+1)));
      }
    }
    if(!used) continue;
    for(int j=0;j<8;j++) {
      int d=sy-y-j;
      if(d< -7 || d>6) continue;
      for(int k=0;k<8;k++)
        block[j][k]=nearer_row(block[j][k],stripe[k]+(U)(d*(d+1)));
    }
  }
  for(int j=0;j<8;j++) for(int k=0;k<8;k++) lampCorners[y+j][z+k][tx]=block[j][k];
}
static void relight(void) {
  for(int ty=0;ty<LAMP_H;ty++) for(int tz=0;tz<=W/8;tz++) for(int tx=0;tx<=W/8;tx++)
    if(lampDirty[ty][tz][tx]) {
      light_tile(tx,ty,tz);
      lampDirty[ty][tz][tx]=0;
    }
}
// Interpolate across the two tangents to the struck face. Removing
// u*(1-u) on each axis restores the quadratic falloff for a single
// light. At a seam shared by lamps, blend the nearest contributions.
static inline int surface_light(int light,V q,int side) {
  enum { Z_STEP=LAMP_W*8, Y_STEP=Z_STEP*Z_STEP };
  int x=(int)(q.x+(side==0 ? .5f : 0));
  int y=(int)(q.y+(side==1 ? .5f : 0));
  int z=(int)(q.z+(side==2 ? .5f : 0));
  const U *corner=(const U *)&lampCorners+x+z*Z_STEP+y*Y_STEP;
  int first=side==0 ? Z_STEP : 1,second=side==1 ? Z_STEP : Y_STEP;
  if(*corner==DARK_CORNER) return light;
  float u=side==0 ? q.z-z : q.x-x;
  float w=side==1 ? q.z-z : q.y-y;
  int a=corner[0],b=corner[first],c=corner[second],d=corner[first+second];
  float squared=.75f+a+u*(b-a-1+u)+w*(c-a-1+w+u*(a+d-b-c));
  return max(light,290-(int)(squared*9));
}
